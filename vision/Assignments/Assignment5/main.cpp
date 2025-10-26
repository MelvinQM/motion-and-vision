/*
* Author: Melvin Moes
* Date: 26-10-2025
* Description:	This program detects capacitors and their wires on PCB images.
*				It performs the following steps for each image in a specified folder:
*				1. Thresholds the image to isolate areas of interest.
*				2. Separates individual capacitors using contours.
*				3. Detects the capacitor head and checks for straightness.
*				4. Detects wires connected to each capacitor, checking for straightness.
*				5. Visualizes the detection results by drawing bounding boxes for heads and lines for wires.
* 
* Argumentation: I decided to detect both wire and head of the capacitor as neither fully detect all defects in the other
*			     It could have been done with just head detection to pass the provided pictures, but in cases of the wire bend but the head is somehow bend to be straight
*				 it would have ignored this capacitor as being a defect which this system now prevents.
*/

#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <iostream>
#include <vector>

struct CapacitorHeadDetectionResult {
	bool tilted;
	cv::RotatedRect rect;
	cv::Mat mask;
};

struct WireDetectionResult {
	bool tilted;
	cv::Vec4f lineParams;
};

std::vector<cv::Mat> loadImagesFromFolder(cv::String folder)
{
	std::vector<cv::String> fileNames;
	cv::glob(folder, fileNames, false);

	std::vector<cv::Mat> images;
	for (const auto& file : fileNames) {
		cv::Mat img = cv::imread(file);
		if (!img.empty()) {
			images.push_back(img);
			std::cout << "Loaded: " << file << "\n";
		}
		else {
			std::cerr << "Failed to load: " << file << "\n";
		}
	}

	return images;
}

cv::Mat thresholdImage(cv::Mat image)
{
	// Create a binary image by thresholding
	cv::Mat gray, threshold;
	cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
	cv::threshold(gray, threshold, 100, 255, cv::THRESH_BINARY_INV);

	// Cutout the pcb from the image
	cv::Mat pcbMask = cv::Mat::ones(image.size(), CV_8UC1) * 255;
	int cutout_height = image.rows / 4;
	cv::rectangle(pcbMask, cv::Point(0, image.rows - cutout_height), cv::Point(image.cols, image.rows), cv::Scalar(0), cv::FILLED);
	cv::bitwise_and(threshold, pcbMask, threshold);

	return threshold;
}

std::vector<cv::Mat> separateCapacitors(const cv::Mat& threshold, int minArea = 50)
{
	std::vector<cv::Mat> capacitorMasks;

	// Find contours of all connected components (capacitors)
	std::vector<std::vector<cv::Point>> contours;
	cv::findContours(threshold, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	for (const auto& contour : contours)
	{
		if (cv::contourArea(contour) < minArea) continue; // skip small noise

		// Create a mask for this individual capacitor
		cv::Mat mask = cv::Mat::zeros(threshold.size(), CV_8UC1);
		cv::drawContours(mask, std::vector<std::vector<cv::Point>>{contour}, 0, cv::Scalar(255), cv::FILLED);

		capacitorMasks.push_back(mask);
	}

	return capacitorMasks;
}

CapacitorHeadDetectionResult detectCapacitorHead(const cv::Mat& capacitorMask, int angleTolerance = 10)
{
	cv::Mat mask = capacitorMask.clone();

	// Remove the wire by using erosion then dilation to restore size of head
	cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
	cv::erode(mask, mask, kernel, cv::Point(-1, -1), 2);
	cv::dilate(mask, mask, kernel, cv::Point(-1, -1), 2);

	// Find contours to get the points of the head to be used in minAreaRect
	std::vector<std::vector<cv::Point>> contours;
	cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	
	double maxArea = 0;
	std::vector<cv::Point> largestContour;
	for (const auto& contour : contours)
	{
		double area = cv::contourArea(contour);
		if (area > maxArea)
		{
			maxArea = area;
			largestContour = contour;
		}
	}

	if (largestContour.empty())
		return { false, cv::RotatedRect(), mask };

	cv::RotatedRect rect = cv::minAreaRect(largestContour);
	float angle = rect.angle;
	bool isTilted = !((std::abs(angle) < angleTolerance) || (std::abs(angle - 90.0f) < angleTolerance));

	return { isTilted, rect, mask };
}

WireDetectionResult detectWire(const cv::Mat& capacitorHeadMask, const cv::Mat& capacitorMask, int angleTolerance = 5)
{
	// Subtract the capacitor head to isolate wire
	cv::Mat wireMask;
	cv::subtract(capacitorMask, capacitorHeadMask, wireMask);

	// Clean the wire mask
	cv::morphologyEx(wireMask, wireMask, cv::MORPH_OPEN,
		cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2, 2)),
		cv::Point(-1, -1), 1);

	std::vector<std::vector<cv::Point>> wireContours;
	cv::findContours(wireMask, wireContours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
	for (const auto& contour : wireContours)
	{
		if (cv::contourArea(contour) < 50) continue;

		cv::Vec4f lineParams;
		cv::fitLine(contour, lineParams, cv::DIST_L2, 0, 0.01, 0.01);
		float vx = lineParams[0];
		float vy = lineParams[1];
		float angle = std::atan2(vy, vx) * 180.0f / CV_PI;
		if (angle < 0) angle += 180.0f;

		bool isStraight = (std::abs(angle) < angleTolerance) || (std::abs(angle - 90.0f) < angleTolerance);
		return { isStraight, lineParams };

	}

	return { true, cv::Vec4f() };
}

int main()
{
	cv::String folder = "Capacitors/*.jpg";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);
	float angleTolerance = 10.0f;
	float wireDeviationTolerance = 5.0f;

	for (auto& image : images)
	{
		cv::Mat detection = image.clone();

		// Threshold image
		cv::Mat threshold = thresholdImage(image);

		// Seperate capacitors
		std::vector<cv::Mat> capacitors = separateCapacitors(threshold);

		// Detect defects in capacitors
		for (size_t i = 0; i < capacitors.size(); ++i)
		{
			cv::Mat capMask = capacitors[i];

			// Detect head bounding box and defects
			CapacitorHeadDetectionResult head = detectCapacitorHead(capMask);

			// Detect wire line and defects
			WireDetectionResult wire = detectWire(head.mask, capMask);

			// Draw head
			cv::Scalar colorHead = head.tilted ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 255, 0);
			cv::Point2f points[4];
			head.rect.points(points);
			for (int j = 0; j < 4; j++)
				cv::line(detection, points[j], points[(j + 1) % 4], colorHead, 2);

			// Draw wire
			if (wire.lineParams != cv::Vec4f())
			{
				float vx = wire.lineParams[0], vy = wire.lineParams[1];
				float x0 = wire.lineParams[2], y0 = wire.lineParams[3];
				cv::Point pt1(cvRound(x0 - vx * 1000), cvRound(y0 - vy * 1000));
				cv::Point pt2(cvRound(x0 + vx * 1000), cvRound(y0 + vy * 1000));
				cv::Scalar colorWire = wire.tilted ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 0, 255);
				cv::line(detection, pt1, pt2, colorWire, 2);
			}

			std::cout << "Capacitor " << i + 1 << ": Head Tilted=" << head.tilted
				<< ", Wire Defective=" << wire.tilted << std::endl;
		}
		
		cv::imshow("Original", image);
		cv::imshow("Detection", detection);

		cv::waitKey(0);
	}

	return 0;
}
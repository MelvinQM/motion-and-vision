/*
Author: Melvin Moes
Date: 
Description:
*/

#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <iostream>
#include <vector>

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


int main()
{
	cv::String folder = "Capacitors/*.jpg";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);
	float angleTolerance = 10.0f;

	for (auto& image : images)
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

		// Detect if capacitor has defects
		// Ideas:
		// - No Wire Method: Use erosion until wire is gone than dilate back to normal size get min rect and see if the angle of this rect is above a threshold.
		// - Cutout capacitor head leaving only a binary image of the wire and fit a line through this binary image than calculate the deviation.

		#pragma region No Wire Method
		
		cv::Mat resultNoWire = image.clone();
		cv::Mat thresholdNoWire = threshold.clone();

		// Remove wire using erosion/dilation
		cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
		cv::erode(thresholdNoWire, thresholdNoWire, kernel, cv::Point(-1, -1), 2);
		cv::dilate(thresholdNoWire, thresholdNoWire, kernel, cv::Point(-1, -1), 2);
		
		// Check if head of capacitor is angled
		std::vector<std::vector<cv::Point>> contours;
		cv::findContours(thresholdNoWire, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		for (const auto& contour : contours)
		{
			if (cv::contourArea(contour) < 50) continue;

			cv::RotatedRect rect = cv::minAreaRect(contour);
			float angle = rect.angle;

			std::cout << "Angle: " << rect.angle << std::endl;
			bool isStraight = (std::abs(angle) < angleTolerance) || (std::abs(angle - 90.0f) < angleTolerance);

			cv::Scalar color = isStraight ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 0, 255);

			cv::Point2f rectPoints[4];
			rect.points(rectPoints);

			for (int j = 0; j < 4; j++)
				cv::line(resultNoWire, rectPoints[j], rectPoints[(j + 1) % 4], color, 2);
		}
		cv::imshow("thresholdNoWire", thresholdNoWire);
		cv::imshow("resultNoWire", resultNoWire);

		#pragma endregion

		cv::waitKey(0);
	}

	return 0;
}
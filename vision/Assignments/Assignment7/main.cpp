/*
Author: Melvin Moes:
Date: 02-10-2025
Description: A program to validate if all pins are straight. If a pin is deemed "straight" it will be drawn green if it is not it will be drawn red.

Argumentation: I first used a simple binary threshold since pins have a high contrast to the background. This does leave noise which needs to be removed.
			   Some pins were not connected to fix this we dilated the image causing all white pixels to expand we then reduce the size again but this keeps connects close neighbours.
			   I can then find all the contours in the image and fit a rectangle around it. We then check the angle to be within a range around 0 or 90 degrees. 
			   0 for the top part of the pins and 90 for the bottom part of the pin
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
	cv::String folder = "pins/*.jpg";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);
	float angleTolerance = 10.0f;

	for (auto& image : images)
	{
		cv::Mat grayImage, thresholdImage;

		// Threshold a gray image and remove small noise
		cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);
		cv::threshold(grayImage, thresholdImage, 80, 255, cv::THRESH_BINARY);
		cv::morphologyEx(thresholdImage, thresholdImage, cv::MORPH_OPEN, cv::Mat(), cv::Point(-1, -1), 2);

		// Connect neighbouring blobs by using dilation
		cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
		cv::dilate(thresholdImage, thresholdImage, kernel, cv::Point(-1, -1), 4);
		cv::erode(thresholdImage, thresholdImage, kernel, cv::Point(-1, -1), 4);

		// Find contours in threshold image
		std::vector<std::vector<cv::Point>> contours;
		cv::findContours(thresholdImage, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
		
		// Draw a rectangle around the contours and get the angle
		cv::Mat result = image.clone();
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
				cv::line(result, rectPoints[j], rectPoints[(j + 1) % 4], color, 2);
		}

		cv::imshow("Result", result);
		cv::waitKey(0);
	}

	return 0;
}
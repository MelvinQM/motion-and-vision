/*
Author: Melvin Moes:
Date: 02-10-2025
Description: A program to count the number of eyes on a dice. 

Argumentation: Because the dice eyes are always red I decided to first create a binary image by using color detection.
			   With the cutout of the mask contours can be found easily by counting these contours the amount of eyes can be found.
			   This could alternatively be done using a Hough transform or circle detection.
*/

#include <opencv2/core/core.hpp>
#include <opencv2/imgcodecs.hpp>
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
	// Lower red range
	cv::Scalar lowerRed1(0, 100, 100);
	cv::Scalar upperRed1(10, 255, 255);

	// Upper red range
	cv::Scalar lowerRed2(160, 100, 100);
	cv::Scalar upperRed2(179, 255, 255);

	cv::String folder = "images/*.png";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);

	for (auto& image : images)
	{
		cv::Mat hsvImage;

		// Convert to HSV
		cv::cvtColor(image, hsvImage, cv::COLOR_BGR2HSV);

		// Create binary image using a hsv upper and lower range 
		cv::Mat mask1, mask2, redMask;
		cv::inRange(hsvImage, lowerRed1, upperRed1, mask1);
		cv::inRange(hsvImage, lowerRed2, upperRed2, mask2);
		cv::bitwise_or(mask1, mask2, redMask);


		std::vector<std::vector<cv::Point>> contours;
		std::vector<cv::Vec4i> hierarchy;
		cv::findContours(redMask, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

		// No need to filter blobs as no other blobs are detected due to there being little noise in the images.

		// Draw and show end result image
		cv::Mat markedImage = image.clone();
		cv::drawContours(markedImage, contours, -1, cv::Scalar(0, 255, 0), 2);
		std::string countText = "Eyes: " + std::to_string(contours.size());
		cv::putText(markedImage, countText, cv::Point(0, markedImage.rows / 4), cv::FONT_HERSHEY_DUPLEX, 1.0, CV_RGB(0, 0, 0), 2);
		cv::imshow("Result", markedImage);

		cv::waitKey(0);
	}

	return 0;
}
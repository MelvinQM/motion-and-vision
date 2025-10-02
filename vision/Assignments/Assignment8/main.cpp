/*
Author: Melvin Moes
Date: 02-10-2025
Source: https://opencv.org/blog/image-filtering-using-convolution-in-opencv/
Description: A program to sharpen a given input image.

Argumentation: To sharpen the image I used a kernel that makes the center 
			   pixel stronger and reduces the effect of the surrounding pixels.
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
	cv::String folder = "images/*.bmp";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);

	for (auto& image : images)
	{
		cv::Mat sharpened = image.clone();
		cv::Mat kernel = (cv::Mat_<float>(3, 3) <<
			0, -1, 0,
			-1, 5, -1,
			0, -1, 0);
		cv::filter2D(image, sharpened, -1, kernel);
		
		cv::imshow("Sharpened", sharpened);
		cv::imshow("Image", image);

		cv::waitKey(0);
	}

	return 0;
}
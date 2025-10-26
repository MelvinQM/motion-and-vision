/*
Author: Melvin Moes:
Date: 26-10-2025
Description: 

Argumentation: 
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
	cv::String folder = "connector/*.jpg";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);

	for (auto& image : images)
	{
		cv::Mat gray, equalized, thresh;
		cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
		cv::equalizeHist(gray, equalized);
		cv::threshold(gray, thresh, 120, 255, cv::THRESH_BINARY_INV);
		
		cv::morphologyEx(thresh, thresh, cv::MORPH_CLOSE, cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3)));
		cv::morphologyEx(thresh, thresh, cv::MORPH_OPEN, cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3)));

		std::vector<cv::Vec4i> lines;
		cv::HoughLinesP(thresh, lines, 1, CV_PI / 180, 50, 80, 2);

		std::vector<cv::Vec4i> filteredLines;
		for (auto& line : lines)
		{
			double dx = line[2] - line[0];
			double dy = line[3] - line[1];
			double length = sqrt(dx * dx + dy * dy);
			if (length > 80) // keep only long lines
				filteredLines.push_back(line);
		}

		cv::Mat result = image.clone();
		for (auto& line : filteredLines)
		{
			cv::line(result, cv::Point(line[0], line[1]), cv::Point(line[2], line[3]), cv::Scalar(0, 0, 255), 2);
		}

		std::string text = "Lines detected: " + std::to_string(filteredLines.size());
		cv::putText(result, text, cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 255, 0), 2);

		cv::imshow("Threshold", thresh);
		cv::imshow("Detected Lines", result);
		cv::waitKey(0);
	}

	return 0;
}
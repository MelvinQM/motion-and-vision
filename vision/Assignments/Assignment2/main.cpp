/*
Author: Melvin Moes
Date: 26-10-2025
Description: Assignment 2: This program detects the two most similar circles in each image using the Hough Circle Transform.
             It then computes the distance between these two circles.

Argumentation:
- Images are converted to grayscale and preprocessed with Gaussian and median blurs to reduce noise and improve quality of circle detection.
- HoughCircles is used to detect all circles in the image.
- The two circles with the most similar radius are selected.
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

static double computeDistance(cv::Point2f p1, cv::Point2f p2)
{
	return std::sqrt((p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y));
}

static std::vector<cv::Vec3f> findBestTwoCircles(const std::vector<cv::Vec3f>& circles) {
    std::vector<cv::Vec3f> result;

    // If circles is less than 2 return
    if (circles.size() < 2) {
        return result;
    }

    // Find the best indices from the list of circles
    int best_i = 0, best_j = 1;
    double min_radius_diff = std::abs(circles[0][2] - circles[1][2]);
    for (size_t i = 0; i < circles.size(); i++) {
        for (size_t j = i + 1; j < circles.size(); j++) {
            double radius_diff = std::abs(circles[i][2] - circles[j][2]);
            if (radius_diff < min_radius_diff) {
                min_radius_diff = radius_diff;
                best_i = i;
                best_j = j;
            }
        }
    }

    // Return the best two circles based on correlation in size
    result.push_back(circles[best_i]);
    result.push_back(circles[best_j]);
    return result;
}

static void drawCirclesAndDistance(cv::Mat& image, const std::vector<cv::Vec3f>& circles)
{
    if (circles.size() != 2) return;

    cv::Vec3f c1 = circles[0];
    cv::Vec3f c2 = circles[1];

    cv::Point2f center1(c1[0], c1[1]);
    cv::Point2f center2(c2[0], c2[1]);

    // Compute distance
    double distance = std::sqrt((center1.x - center2.x) * (center1.x - center2.x) +
        (center1.y - center2.y) * (center1.y - center2.y));

    // Draw circles
    for (const auto& circle : circles) {
        cv::Point center(cvRound(circle[0]), cvRound(circle[1]));
        int radius = cvRound(circle[2]);
        cv::circle(image, center, radius, cv::Scalar(0, 255, 0), 2);  // Outer circle
        cv::circle(image, center, 2, cv::Scalar(0, 0, 255), 3);       // Center point
    }

    // Draw distance as text at midpoint
    cv::line(image, center1, center2, cv::Scalar(255, 0, 0), 2);
    cv::Point2f midPoint = (center1 + center2) * 0.5f;
    std::string text = std::to_string(int(distance)) + " px";
    cv::putText(image, text, midPoint, cv::FONT_HERSHEY_SIMPLEX, 0.8, cv::Scalar(0, 0, 255), 2);
}

int main()
{
    cv::String folder = "Bracket/*.jpg";
    std::vector<cv::Mat> images = loadImagesFromFolder(folder);

    for (auto& image : images)
    {
        cv::Mat gray;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);

        cv::GaussianBlur(gray, gray, cv::Size(9, 9), 2, 2);
        cv::medianBlur(gray, gray, 5);

        std::vector<cv::Vec3f> circles;
        cv::HoughCircles(gray, circles, cv::HOUGH_GRADIENT, 1, gray.rows / 8, 100, 30, 0, 0);

        if (circles.size() >= 2) {
            std::vector<cv::Vec3f> bestCircles = findBestTwoCircles(circles);
            drawCirclesAndDistance(image, bestCircles);
        }

        cv::imshow("Bracket", image);
        cv::waitKey(0);
    }

    return 0;
}
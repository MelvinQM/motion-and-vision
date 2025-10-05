/*
Author: Melvin Moes:
Date: 05-10-2025
Description:
Argumentation:

Guide: 
To create this project I used vcpkg and installed the following packages:
- vcpkg install opencv2:x64-windows
- vcpkg install tesseract:x64-windows

I then configured this project to use vcpkg using this commmand (vcpkg integrate project to find the command) in the nugget package manager terminal:
- Install-Package "vcpkg.C.vcpkg" -Source "C:\vcpkg"

Changed the following settings:
- C/C++ -> Code Generation -> Runtime library = Multi-threaded Debug DLL (/MDd)
- C/C++ -> General -> Additional Include Directories = C:\vcpkg\installed\x64-windows\include\opencv2.4
*/

#include <opencv2/opencv.hpp>
#include <opencv2/highgui.hpp>

#include <iostream>
#include <vector>
#include <tesseract/baseapi.h>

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
	cv::String folder = "OCR/*.bmp";
	std::vector<cv::Mat> images = loadImagesFromFolder(folder);

	tesseract::TessBaseAPI* api = new tesseract::TessBaseAPI();
	if (api->Init("C:\\Tesseract-OCR\\tessdata", "eng")) {
		std::cerr << "Could not initialize tesseract.\n";
		return 1;
	}

    for (auto& image : images)
    {
        cv::Mat gray, threshold;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        
        api->SetImage(gray.data, gray.cols, gray.rows, 1, gray.step);
        api->Recognize(0);

        tesseract::ResultIterator* ri = api->GetIterator();
        tesseract::PageIteratorLevel level = tesseract::RIL_WORD;
        if (ri == nullptr) continue;

        do {
            const char* word = ri->GetUTF8Text(level);
            float conf = ri->Confidence(level);
            int x1, y1, x2, y2;
            ri->BoundingBox(level, &x1, &y1, &x2, &y2);

            if (word == nullptr) continue;

            cv::rectangle(image, cv::Point(x1, y1), cv::Point(x2, y2), cv::Scalar(0, 255, 0), 2);
            cv::putText(image, word, cv::Point(x1, y1 - 5),
                cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 255), 1);

            delete[] word;
        } while (ri->Next(level));

        cv::imshow("OCR Result", image);
        cv::waitKey(0);
    }

    api->End();
    return 0;
}
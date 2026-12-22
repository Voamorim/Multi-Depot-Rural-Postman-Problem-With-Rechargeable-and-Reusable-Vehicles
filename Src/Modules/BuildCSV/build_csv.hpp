#ifndef BUILD_CSV_HPP
#define BUILD_CSV_HPP

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>

using namespace std;

class CsvBuilder {
   	public:
		ofstream csv_file;

		void addLine(const vector<double>& values);
		void addLine(const vector<string>& values);

		CsvBuilder(filesystem::path _csv_file, const vector<string>& labels);
		~CsvBuilder();

	private:
		void addLabels(const vector<string>& labels);
};

#endif
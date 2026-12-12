#pragma once
#include <string>
#include <fstream>

class Pipe {
private:
	int id;
	std::string kilometerMark;
	double length;
	int diameter;
	bool underRepair;
	static int nextPipeID;
	bool isConnected;
public:
	Pipe();

	int getId() const { return id; }
	std::string getKilometerMark() const { return kilometerMark; }
	bool isUnderRepair() const { return underRepair; }
	static int getNextId() {

		return nextPipeID;
	}

	int getDiameter() const { return diameter; }
	bool getIsConnected() const { return isConnected; }
	void setIsConnected(bool state) { isConnected = state; }
	void setDiameter(int d) { diameter = d; }

	void inputPipe();
	void printPipe() const;
	void toggleRepair();
	void saveToFilePipe(std::ofstream& file) const;
	void loadFromFilePipe(std::ifstream& file);
};
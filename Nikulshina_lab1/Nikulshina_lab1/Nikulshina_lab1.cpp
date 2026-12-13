#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <set>
#include <chrono>
#include "Pipe.h"
#include "Station.h"
#include "utils.h"
#include <vector>
#include <queue>
#include <map>
#include <algorithm>

bool filterPipeByName(const Pipe& p, const std::string& name) {
	return p.getKilometerMark().find(name) != std::string::npos;
}

bool filterPipeByRepair(const Pipe& p, const bool& wantRepair) {
	return p.isUnderRepair() == wantRepair;
}

bool filterStationByName(const Station& s, const std::string& name) {
	return s.getName().find(name) != std::string::npos;
}

bool filterStationByInactive(const Station& s, const double& percent) {
	return s.getInactivePercent() >= percent;
}

template <typename TObj, typename T>
std::set<int> Search(const std::unordered_map<int, TObj>& objs, bool(*filter)(const TObj&, const T&), const T& x) {
	std::set<int> subset;
	for (const auto& [id, obj] : objs) {
		if (filter(obj, x)) {
			subset.emplace(id);
		}
	}
	return subset;
}

void printIds(const std::set<int>& ids) {
	if (ids.empty()) {
		std::cout << "Nothing found.\n";
	}
	else {
		std::cout << "Found IDs: ";
		for (int id : ids) std::cout << id << " ";
		std::cout << "\n";
	}
}

std::set<int> selectSubset(const std::set<int>& foundIds) {
	std::cout << "Select IDs to process (1 - All found, 2 - Specific IDs): ";
	int choice = GetCorrectNumber<int>(1, 2);

	if (choice == 1) return foundIds;

	std::set<int> selected;
	std::cout << "Enter ID (0 to finish):\n";
	while (true) {
		int id = GetCorrectNumber<int>(0, Pipe::getNextId() - 1);
		if (id == 0)
			break;
		if (foundIds.contains(id)) {
			selected.emplace(id);
		}
		else {
			std::cout << "ID " << id << " not in found set\n";
		}
	}
	return selected;
}

struct Link {
	int station_in;
	int station_out;
	int pipe_id;
};

bool isPathExist(int start, int end, const std::vector<Link>& links) {
	if (start == end) return true;
	std::queue<int> q;
	std::set<int> visited;
	q.push(start);
	visited.insert(start);

	while (!q.empty()) {
		int current = q.front();
		q.pop();
		for (const auto& link : links) {
			if (link.station_in == current) {
				if (link.station_out == end) return true;
				if (visited.find(link.station_out) == visited.end()) {
					visited.insert(link.station_out);
					q.push(link.station_out);
				}
			}
		}
	}
	return false;
}

void linkStation(std::unordered_map<int, Pipe>& pipes,
	const std::unordered_map<int, Station>& stations,
	std::vector<Link>& links) {

	std::cout << "Enter input Station id: ";
	int in_id = GetCorrectNumber<int>(1, Station::getNextId() - 1);
	std::cout << "Enter output Station id: ";
	int out_id = GetCorrectNumber<int>(1, Station::getNextId() - 1);

	if (stations.find(in_id) == stations.end() || stations.find(out_id) == stations.end()) {
		std::cout << "Station not found.\n";
		return;
	}

	if (isPathExist(out_id, in_id, links)) {
		std::cout << "Error: Link has a cycle.\n";
		return;
	}

	std::cout << "Enter diameter (500, 700, 1000, 1400): ";
	int diam;
	while (true) {
		diam = GetCorrectNumber<int>(500, 1400);
		if (diam == 500 || diam == 700 || diam == 1000 || diam == 1400) break;
		std::cout << "Input only 500, 700, 1000 or 1400: ";
	}

	int found_pipe_id = -1;
	for (auto& [id, p] : pipes) {
		if (!p.getIsConnected() && p.getDiameter() == diam) {
			found_pipe_id = id;
			break;
		}
	}

	if (found_pipe_id != -1) {
		pipes[found_pipe_id].setIsConnected(true);
		links.push_back({ in_id, out_id, found_pipe_id });
		std::cout << "Linked using free pipe id=" << found_pipe_id << "\n";
	}
	else {
		std::cout << "No free pipe with diameter " << diam << " found. Create a new one? (1-yes, 0-no): ";
		if (GetCorrectNumber<int>(0, 1) == 1) {
			Pipe new_pipe;
			new_pipe.setDiameter(diam);
			std::cout << "Enter the kilometer mark for the new pipe: ";
			std::string km;
			INPUT_LINE(std::cin, km);
			new_pipe.setKilometerMark(km);
			std::cout << "Enter length (km): ";
			double len = GetCorrectNumber<double>(0.1, 10000.0);
			new_pipe.setLength(len);
			new_pipe.setIsConnected(true);
			pipes.emplace(new_pipe.getId(), new_pipe);
			links.push_back({ in_id, out_id, new_pipe.getId() });
			std::cout << "Created and linked new pipe id=" << new_pipe.getId() << "\n";
		}
		else {
			std::cout << "Link cancelled.\n";
		}
	}
}

void topologicalSort(const std::unordered_map<int, Station>& stations, const std::vector<Link>& links) {
	if (stations.empty()) {
		std::cout << "No Stations available.\n";
		return;
	}

	std::map<int, int> in_degree;
	for (const auto& [id, st] : stations) in_degree[id] = 0;

	for (const auto& link : links) in_degree[link.station_out]++;

	std::queue<int> q;
	for (const auto& [id, deg] : in_degree) {
		if (deg == 0) q.push(id);
	}

	std::vector<int> order;
	while (!q.empty()) {
		int current = q.front();
		q.pop();
		order.push_back(current);

		for (const auto& link : links) {
			if (link.station_in == current) {
				int next_st = link.station_out;
				in_degree[next_st]--;
				if (in_degree[next_st] == 0) q.push(next_st);
			}
		}
	}

	if (order.size() != stations.size()) {
		std::cout << "Graph contains a cycle (Sort is impossible).\n";
		return;
	}

	std::cout << "Topological order of Stations: ";
	for (int id : order) std::cout << id << " ";
	std::cout << "\n";
}

void deletePipeSafe(std::unordered_map<int, Pipe>& pipes, std::vector<Link>& links) {
	if (pipes.empty()) {
		std::cout << "No pipes available\n";
		return;
	}
	std::cout << "Enter pipe ID to delete: ";
	int id = GetCorrectNumber<int>(1, Pipe::getNextId() - 1);

	bool is_linked = false;
	for (size_t i = 0; i < links.size(); ++i) {
		if (links[i].pipe_id == id) {
			is_linked = true;
			std::cout << "This pipe connects Station " << links[i].station_in
				<< " and Station " << links[i].station_out << ".\n";
			std::cout << "Do you want to disconnect it and delete? (1 - yes, 0 - no): ";

			if (GetCorrectNumber<int>(0, 1) == 1) {
				links.erase(links.begin() + i);
				std::cout << "Link disconnected.\n";
			}
			else {
				std::cout << "Deletion cancelled.\n";
				return;
			}
			break;
		}
	}

	if (pipes.erase(id) > 0) std::cout << "Pipe deleted\n";
	else std::cout << "Pipe not found\n";
}

void deleteStationSafe(std::unordered_map<int, Station>& stations, std::unordered_map<int, Pipe>& pipes, std::vector<Link>& links) {
	if (stations.empty()) {
		std::cout << "No stations available\n";
		return;
	}
	std::cout << "Enter station ID to delete: ";
	int id = GetCorrectNumber<int>(1, Station::getNextId() - 1);

	bool has_links = false;
	for (const auto& link : links) {
		if (link.station_in == id || link.station_out == id) {
			has_links = true;
			break;
		}
	}

	if (has_links) {
		std::cout << "Station is involved in connections. Delete it and disconnect all its pipes? (1 - yes, 0 - no): ";
		if (GetCorrectNumber<int>(0, 1) == 0) {
			std::cout << "Deletion cancelled.\n";
			return;
		}

		for (int i = 0; i < links.size(); i++) {
			if (links[i].station_in == id || links[i].station_out == id) {
				pipes[links[i].pipe_id].setIsConnected(false);
				links.erase(links.begin() + i);
				i--;
			}
		}
		std::cout << "All connected links were removed, pipes are now free.\n";
	}

	if (stations.erase(id) > 0) std::cout << "Station deleted \n";
	else std::cout << "Station not found\n ";
}

void showMenu() {
	std::cout << "Control menu\n";
	std::cout << "1. Add a pipe\n";
	std::cout << "2. Add a station\n";
	std::cout << "3. View all objects\n";
	std::cout << "4. Search pipes\n";
	std::cout << "5. Search stations\n";
	std::cout << "6. Edit a pipe\n";
	std::cout << "7. Edit a station\n";
	std::cout << "8. Batch edit pipes\n";
	std::cout << "9. Delete a pipe\n";
	std::cout << "10. Delete a station\n";
	std::cout << "11. Save to file\n";
	std::cout << "12. Load from file\n";
	std::cout << "13. Link Stations\n";
	std::cout << "14. Topological Sort\n";
	std::cout << "0. Exit\n";
	std::cout << "Choose action: ";
}

int main() {
	redirect_output_wrapper cerr_out(std::cerr);
	std::string time = std::format("{:%d_%m_%Y %H_%M_%OS}", std::chrono::system_clock::now());
	std::ofstream logfile("log_" + time);
	if (logfile)
		cerr_out.redirect(logfile);

	std::unordered_map<int, Pipe> pipes;
	std::unordered_map<int, Station> stations;
	std::vector<Link> links;

	while (true) {
		showMenu();
		int choice = GetCorrectNumber<int>(0, 14);

		switch (choice) {
		case 1: {
			Pipe p;
			p.inputPipe();
			pipes.emplace( p.getId(), p );
			break;
		}

		case 2: {
			Station s;
			s.inputStation();
			stations.emplace( s.getId(), s );
			break;
		}

		case 3: {
			std::cout << " \n  Pipes : \n ";
			if (pipes.empty()) 
				std::cout << "No pipes. \n";
			for (const auto& [id, p] : pipes) 
				p.printPipe();

			std::cout << " \n  Stations : \n ";
			if (stations.empty()) 
				std::cout << "No stations. \n";
			for (const auto& [id, s] : stations)
				s.printStation();
			break;
		}

		case 4: {
			std::cout << "Search pipes : \n 1. By name \n 2. By repair status \n Choice :  ";
			int sub = GetCorrectNumber<int>(1, 2);
			std::set<int> found;
			if (sub == 1) {
				std::cout << "Enter name: ";
				std::string name;
				INPUT_LINE(std::cin, name);
				found = Search(pipes, filterPipeByName, name);
			} else if (sub == 2) {
				std::cout << "Under repair ? (1/0 or yes/no) : ";
				std::string val;
				INPUT_LINE(std::cin, val);
				bool wantRepair = (val == "1" || val == "yes");
				found = Search(pipes, filterPipeByRepair, wantRepair);
			}
			printIds(found);
			break;
		}

		case 5: {
			std::cout << "Search stations : \n 1. By name \n 2.By inactive % \n Choice : ";
			int sub = GetCorrectNumber<int>(1, 2);
			std::set<int> found;
			if (sub == 1) {
				std::cout << "Enter name : ";
				std::string name;
				INPUT_LINE(std::cin, name);
				found = Search(stations, filterStationByName, name);
			} else if (sub == 2) {
				std::cout << "Min inactive % : ";
				double percent = GetCorrectNumber<double>(0.0, 100.0);
				found = Search(stations, filterStationByInactive, percent);
			}
			printIds(found);
			break;
		}

		case 6: {
			if (pipes.empty()) {
				std::cout << "No pipes available\n";
				break;
			}
			std::cout << "Enter pipe ID to edit: ";
			int id = GetCorrectNumber<int>(1, Pipe::getNextId() - 1);
			if (pipes.contains(id)) {
				pipes[id].printPipe();
				std::cout << "Edit pipe? 1 - yes, 0 - no\n";
				int sub = GetCorrectNumber<int>(0, 1);
				if (sub == 1) {
					pipes[id].toggleRepair();
					std::cout << "Pipe updated\n";
				}
				else if (sub == 0) {
					std::cout << "Pipe no updated\n";
				}
			}
			else {
				std::cout << "Pipe is not found\n";
			}
			break;
		}

		case 7: {
			if (stations.empty()) {
				std::cout << "No stations available\n";
				break;
			}
			std::cout << "Enter station ID to edit: ";
			int id = GetCorrectNumber<int>(1, Station::getNextId() - 1);
			if (stations.contains(id)) {
				stations[id].printStation();
				std::cout << "Manage workshops\n";
				std::cout << "1. Start a workshop\n";
				std::cout << "2. Stop a workshop\n";
				std::cout << "0. Cancel\n";
				std::cout << "Your choice: \n";

				int sub = GetCorrectNumber<int>(0, 2);

				if (sub == 1) {
					stations[id].startWorkshop();
				}
				else if (sub == 2) {
					stations[id].stopWorkshop();
				}
			}
			else {
				std::cout << "Station not found\n";
			}
			break;
		}

		case 8: {
			if (pipes.empty()) {
				std::cout << "No pipes available\n";
				break;
			}
			std::cout << "Batch edit pipes : \n 1. By name \n 2. By repair status \n Choice: ";
			int sub = GetCorrectNumber<int>(1, 2);
			std::set<int> found;
			if (sub == 1) {
				std::cout << "Enter name : ";
				std::string name;
				INPUT_LINE(std::cin, name);
				found = Search(pipes, filterPipeByName, name);
			}
			else if (sub == 2) {
				std::cout << "Under repair? (0/1): ";
				bool wantRepair = (GetCorrectNumber<int>(0, 1) == 1);
				found = Search(pipes, filterPipeByRepair, wantRepair);
			}
			printIds(found);
			if (found.empty()) break;

			std::set<int> selected = selectSubset(found);
			if (selected.empty()) break;

			std::cout << "Action:\n 1. Set repair status\n 2. Delete pipes\n Choice: ";
			int action = GetCorrectNumber<int>(1, 2);

			if (action == 1) {
				std::cout << "Set under repair ? (1/0): ";
				int r = GetCorrectNumber<int>(0, 1);
				for (int id : selected) {
						if ((r == 1 && !pipes[id].isUnderRepair()) || (r == 0 && pipes[id].isUnderRepair())) {
							pipes[id].toggleRepair();
						}
					}
				std::cout << "Edited " << selected.size() << " pipes\n";
			}
			else if (action == 2) {
				for (int id : selected) {
					pipes.erase(id);
					for (int i = 0; i < links.size(); i++) {
						if (links[i].pipe_id == id) {
							links.erase(links.begin() + i);
							i--;
						}
					}
				}
				std::cout << "Deleted " << selected.size() << " pipes\n";
			}
			break;
		}

		case 9 : {
			deletePipeSafe(pipes, links);
			break;
		}

		case 10: {
			deleteStationSafe(stations, pipes, links);
			break;
		}

		case 11: {
			std::cout << "Enter filename to save : ";
			std::string filename;
			INPUT_LINE(std::cin, filename);
			std::ofstream file(filename);

			if (!file.is_open()) {
				std::cout << "Error: Failed to open file\n";
			}
			else {
				file << pipes.size() << "\n";
				for (const auto& [id, p] : pipes) p.saveToFilePipe(file);
				file << stations.size() << "\n";
				for (const auto& [id, s] : stations) s.saveToFileStation(file);
				file << links.size() << "\n";
				for (const auto& link : links) {
					file << link.station_in << " " << link.station_out << " " << link.pipe_id << "\n";
				}
				file.close();
				std::cout << "Saved \n";
			}
			break;
		}

		case 12: {
			std::cout << "Enter filename to load : ";
			std::string filename;
			INPUT_LINE(std::cin, filename);
			std::ifstream file(filename);
			if (!file.is_open()) {
				std::cout << "Failed to open file\n";
			}
			else {
				pipes.clear();
				stations.clear();
				links.clear();
				size_t n;
				file >> n;
				for (size_t i = 0; i < n; i++) {
					Pipe p;
					p.loadFromFilePipe(file);
					pipes.emplace( p.getId(), p );
				}
				file >> n;
				for (size_t i = 0; i < n; i++) {
					Station s;
					s.loadFromFileStation(file);
					stations.emplace( s.getId(), s );
				}
				file >> n;
				for (size_t i = 0; i < n; i++) {
					Link link;
					file >> link.station_in >> link.station_out >> link.pipe_id;
					links.push_back(link);
				}
				file.close();
				std::cout << "Loaded" << pipes.size() << " pipes, " << stations.size() << " stations \n";
			}
			break;
		}

		case 13: {
			linkStation(pipes, stations, links);
			break;
		}
		case 14: {
			topologicalSort(stations, links);
			break;
		}

		case 0: {
			std::cout << " Exiting program \n";
			return 0;
		}
		default: {
			std::cout << "Error. Enter a valid number\n";
		}
	}
	}
	return 0;
}
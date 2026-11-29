#include "CampusCompass.h"

#include <string>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <regex>
#include <queue>
#include <array>
#include <algorithm>

using namespace std;

CampusCompass::CampusCompass() {
    this->student_info = {};
    this->loc_name = {};
    this->classes = {};

}

bool CampusCompass::ParseCSV(const string &edges_filepath, const string &classes_filepath) {
    ifstream edges(edges_filepath);
    if (!edges.is_open()) {
        return false;
    }
    string line;
    while (getline(edges, line)) {
        if (line.at(0) == 'L') {
            continue; // skip the header
        }
        vector<string> row;
        stringstream ss(line);
        string value;
        while (getline(ss, value, ',')) {
            row.push_back(value);
        }
        int loc1 = stoi(row[0]);
        int loc2 = stoi(row[1]);
        int time = stoi(row[4]);
        loc_name[loc1] = row[2];
        loc_name[loc2] = row[3];
        graph[loc1].insert(EdgeInfo(loc2, time));
        graph[loc2].insert(EdgeInfo(loc1, time));
    }
    ifstream classy(classes_filepath);
    if (!classy.is_open()) {
        return false;
    }
    while (getline(classy, line)) {
        if (line.at(1) == 'l') {
            continue; // skip the header
        }
        vector<string> row;
        stringstream ss(line);
        string value;
        while (getline(ss, value, ',')) {
            row.push_back(value);
        }
        int location = stoi(row[1]);
        classes[row[0]].second = location;
    }
    return true;
}

string CampusCompass::ParseCommand(const string &command) {
    string result = "unsuccessful";
    // do whatever regex you need to parse validity
    try {
        stringstream args(command);
        string main;
        args >> main;
        if (main == "insert") { // no i will not use regex for this its a waste of time
            try {
                string name;
                int ufid;
                int home_id;
                int n;
                args >> quoted(name) >> ufid >> home_id >> n;
                if (args && validateName(name) && validateUFID(ufid) && !validateRegistered(ufid)) {
                    vector<string> class_codes;
                    string value;
                    int count = 0;
                    while (getline(args, value, ' ')) {
                        if (validateClass(value)) {
                            count++;
                            class_codes.push_back(value);
                        }
                    }
                    if (count == n && this->insert(name, ufid, home_id, class_codes)) {
                        result = "successful";
                    }
                }
            } catch (...) {}
        } else if (main == "remove") {
            int ufid;
            args >> ufid;
            if (args && !(args >> std::ws) && this->remove(ufid)) {
                result = "successful";
            }
        } else if (main == "dropClass") {
            int ufid;
            string class_code;
            args >> ufid >> class_code;
            if (args && !(args >> ws) && this->dropClass(ufid, class_code)) {
                result = "successful";
            }
        } else if (main == "replaceClass") {
            string ufidS;
            string class_to_remove;
            string class_to_add;
            args >> ufidS >> class_to_remove >> class_to_add;
            if (args && !(args >> ws) && this->replaceClass(stoi(ufidS), class_to_remove, class_to_add)) {
                result = "successful";
            }
        } else if (main == "removeClass") {
            string class_code;
            args >> class_code;
            if (args && !(args >> ws)) {
                if (int temp = this->removeClass(class_code) >= 0) { // in-line-if instantiation still scares me
                    result = to_string(temp);
                }
            }

        } else if (main == "toggleEdgesClosure") { // always given valid edges that's nice
            int n;
            args >> n;
            int from;
            int to;
            int count = 0;
            vector<pair<int,int>> edges;
            while (args >> from >> to) {
                count++;
                edges.emplace_back(from, to);
            }
            if (count == n && this->toggleEdges(edges)) {
                result = "success";
            }

        } else if (main == "checkEdgeStatus") {
            int locA;
            int locB;
            args >> locA >> locB;
            if (args && !(args >> ws)) {
                int code = this->checkEdgeBad(locA, locB);
                if (code == 1) {
                    result = "closed";
                } else if (code == 0) {
                    result = "open";
                } else {
                    result = "DNE";
                }
            }
        } else if (main == "isConnected") {
            int locA;
            int locB;
            args >> locA >> locB;
            if (args && !(args >> ws) && this->isConnected(locA, locB)) {
                result = "success";
            }
        } else if (main == "printShortestEdges") {

        } else if (main == "printStudentZone") {

        }
    } catch (const exception& e) {
        cerr << "remember to remove this, but error: " << endl << e.what() << endl;;

    }
    return result;
}

bool CampusCompass::insert(const string& name, const int& ufid, const int& home_id, const vector<string>& classes_taking)  {
    if (!validateUFID(ufid) || validateRegistered(ufid) || !validateLocation(home_id)) {// making sure the student is unique
        return false;
    } // THIS ONE HAS TO BE VALIDATED OUTSIDE THE FUNCTION, OR ELSE IT WILL DO HALF OF IT AND THEN HALT WHICH IS BAD
    student_info[ufid] = make_pair(name, home_id);
    for (string class_code : classes_taking) {
        if (validateClass(class_code)) {
            classes[class_code].first.insert(ufid); // add student to that class
            student_schedule[ufid].insert(class_code); // add class to that student lol
        } else {
            return false;
        }
    }
    return true;

}

bool CampusCompass::remove(const int& ufid) {
    if (!validateUFID(ufid) || !validateRegistered(ufid)) {
        return false;
    }
    unordered_set<string> schedule = student_schedule[ufid];
    for (string class_code : schedule) { // removing student from all of their classes. if empty, just skips
        if (!dropClass(ufid, class_code)) {
            return false;
        }
    }
    return true;
}

bool CampusCompass::dropClass(const int& ufid, const string& class_code) {
    if (validateUFID(ufid) && validateRegistered(ufid) && student_schedule[ufid].count(class_code) && validateClass(class_code) && classes[class_code].first.count(ufid)) {
        classes[class_code].first.erase(ufid);
        student_schedule[ufid].erase(class_code);
        if (student_schedule[ufid].empty()) {
            student_schedule.erase(ufid);
            student_info.erase(ufid); // erasing the student's entry itself
        }
        return true;
    }
    return false;

}

bool CampusCompass::addClass(const int& id, const string& class_code) { // add a class to a student's schedule (and that student to the classes roster)
    if (validateUFID(id) && validateRegistered(id) && !student_schedule[id].count(class_code) && validateClass(class_code) && !classes[class_code].first.count(id) && student_schedule[id].size() < 6) {
        classes[class_code].first.insert(id); // add student to that class
        student_schedule[id].insert(class_code); // add class to that student
        return true;
    } else {
        return false;
    }
}

bool CampusCompass::replaceClass(const int& ufid, const string& class_to_remove, const string& class_to_add) {
    if (!validateUFID(ufid) || !validateClass(class_to_add) || !validateClass(class_to_remove) || !validateRegistered(ufid)) {
        return false;
    }
    return this->dropClass(ufid, class_to_remove) && this->addClass(ufid, class_to_add);
}

int CampusCompass::removeClass(const string& class_code) {
    if (!validateClass(class_code) || classes[class_code].first.empty()) {
        return -1;
    }
    int num = classes[class_code].first.size();
    for (int id : classes[class_code].first) {
        student_schedule[id].erase(class_code);
    }
    classes[class_code].first.clear();
    return num;
}

bool CampusCompass::toggleEdges(const vector<pair<int, int>>& edges) { // always given valid edges, and i hope not duplicates
    int count = 0;
    try {
        for (auto [fst, snd] : edges) {
            // for (auto& i : graph[fst]) { // sets don't really work :C
            //     if (i.to == snd) {
            //         i.closed = !i.closed;
            //         check++;
            //         break;
            //     }
            // }
            // for (auto& i : graph[snd]) {
            //     if (i.to == fst) {
            //         i.closed = !i.closed;
            //         check++;
            //         break;
            //     }
            // }
            graph[fst].find(snd)->toggle();
            graph[snd].find(fst)->toggle();
            if (graph[fst].find(snd)->closed == graph[snd].find(fst)->closed) {
                count++;
            }
        }
        return count == static_cast<int>(edges.size());
    } catch (...) {
        return false;
    }
}

int CampusCompass::checkEdgeBad(const int& id_a, const int& id_b) { // -1 dne, 0 open, 1 closed
    if (graph.count(id_a)) {
        for (auto edge : graph[id_a]) {
            if (edge.to == id_b) {
                return edge.closed;
            }
        }
    }
    return -1;
}

bool CampusCompass::isConnected(const int& id_a, const int& id_b) { // me when BFS s-t path
    queue<int> q;
    unordered_set<int> seen;
    q.push(id_a);
    seen.insert(id_a);
    while (!q.empty()) {
        int source = q.front();
        q.pop();
        for (const EdgeInfo e: graph[source]) { // i could do the .count to skip iterating to find if id_b is adjacent, but i have to loop regardless to add all unseen ones so might as well
            if (e.to == id_b && !e.closed) {
                return true;
            }
            if (!seen.count(e.to) && !e.closed) {
                seen.insert(e.to);
                q.push(e.to);
            }
        }
    }

    return false;
}

const pair<array<int,57>, array<int,57>> CampusCompass::getDijkstraMap(const int& source_loc) { // me when dijkstras
    //vector<int> locations(student_schedule[ufid].size(), -1); // i need to browse cppref more this is cool
    array<int,57> dv; // index is location, so ignoring 0 to makeit match
    array<int,57> pv;
    dv.fill(INT_MAX);
    pv.fill(-1);

    unordered_set<int> visited;
    dv[source_loc] = 0;
    for (int n = 1; n <= 56; n++) { // probably skims out one that are unreachable
        int next_index = -1;
        int min_value = INT_MAX;
        for (int i = 1; i < static_cast<int>(dv.size()); i++) { // O(56) hmmmmm do i hear constanttttttt
            if (!visited.count(i) && dv[i] < min_value) { // shoullllldddddd skim out ones that are unreachable, since they will still be at dv = INT_MAX
                next_index = i;
                min_value = dv[i];
            }
        }
        if (next_index > 0) {
            visited.insert(next_index);
            for (EdgeInfo edge : graph[next_index]) { // all adjacents, next index is "u" and the edge is "v"
                if (dv[next_index] + edge.time < dv[edge.to] && !visited.count(edge.to) && !edge.closed) {
                    dv[edge.to] = dv[next_index] + edge.time;
                    pv[edge.to] = next_index;
                }
            }
        } // else break maybe?
    }
    // for (int i = 0; i <= 56; i++) {
    //     cout <<i << ", " << dv[i] << ", " << pv[i] << endl;
    // }
    return {dv,pv};
}

vector<string> CampusCompass::printShortestEdges(const int& ufid) {
    if (!validateUFID(ufid) || !validateRegistered(ufid)) {
        return {{"Bad", "Read"}};
    }
    auto dp = getDijkstraMap(student_info[ufid].second);
    vector<string> result;
    for (string class_code : student_schedule[ufid]) {
        int dist = dp.first[classes[class_code].second];
        if (dist != INT_MAX) {
            result.emplace_back(class_code + ": " + to_string(dist));
        } else {
            result.emplace_back(class_code + ": -1");
        }
    }
    sort(result.begin(), result.end());
    result.emplace(result.begin(),"Time For Shortest Edges: " + student_info[ufid].first);
    return result;
}

int CampusCompass::printStudentZone(const int& ufid) { // me when prims
    if (!validateUFID(ufid) || !validateRegistered(ufid)) {
        return -900; // because
    }
    auto dp = getDijkstraMap(student_info[ufid].second);
    unordered_set<int> subgraph;
    for (string class_code : student_schedule[ufid]) { // POSSIBLY this takes O(E), i think
        int locId = classes[class_code].second; // location of the class
        while (locId != -1 && !subgraph.count(locId) && dp.first[locId] < INT_MAX) {
            subgraph.insert(locId);
            locId = dp.second[locId];
        }
    } // after this, the sub graph has all the location ids we need to MST
    unordered_set<int> primsIn;
    auto iter = subgraph.begin();
    primsIn.insert(*iter);
    subgraph.erase(*iter);
    int mst = 0;
    while (!subgraph.empty()) {
        EdgeInfo min_edge = EdgeInfo(-1,900);
        for (int loc : primsIn) { // finding minimum valid edge, O(E) of mst
            for (EdgeInfo edge : graph[loc]) {
                if (edge.time < min_edge.time && subgraph.count(edge.to) && !primsIn.count(edge.to) && !subgraph.count(loc) && primsIn.count(loc)) { // only using the one with "to" outside to i dont have to dig up the "from" in the other case.
                    min_edge = edge;
                }
            }
        }
        mst += min_edge.time;
        primsIn.insert(min_edge.to);
        subgraph.erase(min_edge.to);
    }
    return mst;
}

bool CampusCompass::validateUFID(const int& ufid) { // only for use when inserting a new student, because it contains uniqueness
    try {
        string ufidS = to_string(ufid);
        regex reg = regex("[0-9]{8}");
        return regex_match(ufidS, reg);
    } catch (...) {
        return false;
    }
}

bool CampusCompass::validateRegistered(const int& ufid) { // extremely necessary lol
    return this->student_info.count(ufid);
}

bool CampusCompass::validateName(const string& name) {
    try {
        regex reg = regex("[A-Za-z ]*");
        return regex_match(name, reg);
    } catch (...) {
        return false;
    }
}

bool CampusCompass::validateClass(const string& class_code) {
    try {
        regex reg = regex("[A-Z]{3}[0-9]{4}");
        return regex_match(class_code, reg) && classes.count(class_code);
    } catch (...) {
        return false;
    }
}

bool CampusCompass::validateLocation(const int& loc_id) {
    try {
        return this->loc_name.count(loc_id);
    } catch (...) {
        return false;
    }
}
bool CampusCompass::validateAdjacent(const int& from, const int& to) {
    try {
        return graph[from].count(to) && !graph[from].find(to)->closed; // the first is nullptr catching
    } catch (...) {
        return false;
    }
}




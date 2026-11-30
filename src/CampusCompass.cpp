#include "CampusCompass.h"

#include <string>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <regex>
#include <queue>
#include <algorithm>
#include <climits>
using namespace std;

CampusCompass::CampusCompass() {
    this->graph = {};
    this->student_info = {};
    this->student_schedule = {};
    this->loc_name = {};
    this->classes = {}; // wow this is a very eventful constructor
    /*
     * this->graph maps a location id to an EdgeInfo object, representing an edge with a
     * location id "to", time, and closed boolean. graph represents an adjacency list, though with an unordered_set
     * to have O(1) .find
     *
     * student_info maps a student's UFID to a pair containing that student's name,
     * and the location id of where they live
     *
     * student_schedule maps a student's UFID to an unordered set containing all the class codes corresponding to
     * classes they are in, and is refered to as the "schedule", or being "registered" in that class in comments below
     *
     * loc_name maps a location id to it's name. simple
     *
     * classes maps a class code string, ie COP3503, to both the location id of the classroom, and an unordered set
     * containing the UFIDs of the students registered for that class, referred to as the "roster" (graph[class_code].first)
     */
}
/*
 * This is the function that loads the CSVs into the
 * datastructures Graph and Classes respectively
 */
bool CampusCompass::ParseCSV(const string &edges_filepath, const string &classes_filepath) {
    ifstream edges(edges_filepath);
    if (!edges.is_open()) { // basic file reading junk
        return false;
    }
    string line;
    while (getline(edges, line)) {
        if (line.at(0) == 'L') {
            continue; // skip the header
        }
        vector<string> row; // loc1 loc2 name1 name2 time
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
            continue; // skip the header, that has C(l)ass at the beginning
        }
        vector<string> row; //ClassCode,LocationID, and then extra credit data i dont use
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
/* This is the main entry point into the function. It takes in one command line
 * (seperation is done outside), then parses and calls the correct function for said command.
 *
 * It also handles all string outputs: the member functions return booleans/raw data, and then this
 * program returns the desired output in string form, in order to make sure extra couts don't happen
 *
 * It has very little validation, only for correct number of arguments and correct types for the command itself
 */
string CampusCompass::ParseCommand(const string &command) {
    string result = "unsuccessful"; // default result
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
                if (args && validateName(name) && validateUFID(ufid) && !validateEnrolled(ufid)) {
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
            args >> ufid; // args is making sure that all the reads went well (includes not enough arguments), and !(args >> ws) is testing if there are extra arguments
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
                int temp = this->removeClass(class_code);
                if (temp >= 0) {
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
                result = "successful";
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
                result = "successful";
            }
        } else if (main == "printShortestEdges") {
            int ufid;
            args >> ufid;
            if (args && !(args >> ws)) {
                vector<string> components = this->printShortestEdges(ufid);
                result = "";
                for (string component : components) {
                    result += component; // each component is just one line in the output string
                    result += "\n";
                }
                result.pop_back(); // removing the final \n
            }
        } else if (main == "printStudentZone") {
            int ufid;
            args >> ufid;
            if (args && !(args >> ws)) {
                result = "Student Zone Cost For " + student_info[ufid].first + ": " + to_string(this->printStudentZone(ufid));
            }
        }
    } catch (const exception& e) {
        cerr << endl << e.what() << endl; // don't think this is reachable
    }
    return result;
}
/* This is for the insert command. It's validation is weird in the ParseCommand function since every
 * class needs to be validated before entering the function, so it doesnt add half of the classes and then stop.
 *
 * It sets up student info with a name and the residence location id,
 * then adds each class to the student's schedule, and this student to each class' roster
 */
bool CampusCompass::insert(const string& name, const int& ufid, const int& home_id, const vector<string>& classes_taking)  {
    if (!validateUFID(ufid) || validateEnrolled(ufid) || !validateLocation(home_id)) {// making sure the student is unique
        return false;
    }
    student_info[ufid] = make_pair(name, home_id);
    for (string class_code : classes_taking) {
        if (validateClass(class_code)) {
            classes[class_code].first.insert(ufid); // add student to that class
            student_schedule[ufid].insert(class_code); // add class to this student
        } else {
            return false;
        }
    }
    return true;

}
/* Validates, then grabs the student's schedule and drops each class.
 * see dropClass
 */
bool CampusCompass::remove(const int& ufid) {
    if (!validateUFID(ufid) || !validateEnrolled(ufid)) {
        return false;
    }
    unordered_set<string> schedule = student_schedule[ufid];
    for (string class_code : schedule) { // removing student from all of their classes. if empty, just skips
        if (!dropClass(ufid, class_code)) {
            return false; // should never run since insert maes sure all of the classes are set up properly
            // but best to be safe, or this would have the same issue as Insert.
        }
    }
    return true;
}
/* This takes a student and drops one class from their schedule, and removes that student from the class' roster.
 * if the student ends up with no classes, it removes them from the data structures
 *
 * Makes sure that the student is valid and in the data structure, that the class is good and exists, and they both agree that the student is in the class
 */
bool CampusCompass::dropClass(const int& ufid, const string& class_code) {
    if (validateUFID(ufid) && validateClass(class_code) && validateEnrolled(ufid) && validateRegistered(ufid, class_code)) {
        classes[class_code].first.erase(ufid);
        student_schedule[ufid].erase(class_code);
        if (student_schedule[ufid].empty()) { // doing Remove command
            student_schedule.erase(ufid);
            student_info.erase(ufid); // erasing the student's entry itself
        }
        return true;
    }
    return false;

}
/* This is a helper, basically reverse of dropClass in terms of validation and effect
 */
bool CampusCompass::addClass(const int& ufid, const string& class_code) { // add a class to a student's schedule (and that student to the classes roster)
    if (validateUFID(ufid) && validateEnrolled(ufid) && validateClass(class_code) && !validateRegistered(ufid, class_code) && student_schedule[ufid].size() < 6) {
        classes[class_code].first.insert(ufid); // add student to that class
        student_schedule[ufid].insert(class_code); // add class to that student
        return true;
    } else {
        return false;
    }
}
/* adds,then removes. important, because if the drop would remove
 * the student, then we dont want to go forward with the adding.
 */
bool CampusCompass::replaceClass(const int& ufid, const string& class_to_remove, const string& class_to_add) {
    if (!validateUFID(ufid) || !validateClass(class_to_add) || !validateClass(class_to_remove) || !validateEnrolled(ufid) || !validateRegistered(ufid, class_to_remove) || validateRegistered(ufid, class_to_add)) {
        return false;
    }
    return this->addClass(ufid, class_to_add) && this->dropClass(ufid, class_to_remove);
}
/* validates that a class exists and has students, then removes that class from every student's schedule that has it, and clears its own roster
 * makes num beforehand because it's lost when we remove, so it can return the students that got removed from it
 */
int CampusCompass::removeClass(const string& class_code) {
    if (!validateClass(class_code) || classes[class_code].first.empty()) {
        return -1;
    }
    int num = classes[class_code].first.size();
    for (int id : classes[class_code].first) { // looping through student ids in this class
        student_schedule[id].erase(class_code); // clear the class from the student's schedule
    }
    classes[class_code].first.clear(); // clear the roster
    return num;
}
/* loops over a vector of location pairs (edges), then toggles both versions of the edge, and makes sure that they are synced, before tallying to make sure all of them did.
 * The reason we need to toggle two is that an adjacency list is that an adjacency list contains directional edges (only to is stored in the edge), so to make the undirected graph we need (to, from) and (from, to).
 */
bool CampusCompass::toggleEdges(const vector<pair<int, int>>& edges) {
    try {
        int count = 0;
        for (auto [fst, snd] : edges) {
            graph[fst].find(snd)->toggle();
            graph[snd].find(fst)->toggle();
            if (graph[fst].find(snd)->closed == graph[snd].find(fst)->closed) {
                count++;
            }
        }
        return count == static_cast<int>(edges.size()); // checking if we toggled the same number of edges as there were inputted
    } catch (...) {
        return false; // doesn't catch nullptr for bad edges, but we always get good edges thank goodness
    }
}
/* returns the state of the edge between location a and b, and if it exists.
 * 0 is open, because I wanted boolean statements to treat closed and dne as the same,
 * but I never ended up using this because it needs the locations beforehand
 * false is 0, anything else is true, but true maps to 1
 */
int CampusCompass::checkEdgeBad(const int& id_a, const int& id_b) { // -1 dne, 0 open, 1 closed
    if (validateLocation(id_a)) {
        auto edge = graph[id_a].find(id_b); // i love unordered sets and maps
        if (edge != graph[id_a].end()) {
            return edge->closed;
        }
    }
    return -1;
}
/* does a BFS style s-t path to check if two locations are pathable.
 * this does not take into account time, only open/closed paths
 */
bool CampusCompass::isConnected(const int& id_a, const int& id_b) { // me when BFS s-t path
    if (!validateLocation(id_a) || !validateLocation(id_b)) {
        return false;
    }
    queue<int> q;
    unordered_set<int> seen;
    q.push(id_a);
    seen.insert(id_a);
    while (!q.empty()) { // max is number of locations
        int source = q.front();
        q.pop();
        for (const EdgeInfo e: graph.at(source)) { // i could do the .count to skip iterating to find if id_b is adjacent, but i have to loop regardless to add all unseen ones so might as well
            if (e.to == id_b && !e.closed) { // did we find it
                return true;
            }
            if (!seen.count(e.to) && !e.closed) { // if not, have we not been there yet and can go there
                seen.insert(e.to);
                q.push(e.to);
            }
        }
    }

    return false;
}
/* this is doing Dijkstra's algorithm to find the shortest distance to every node from a source.
 * it returns the whole dv and pv vectors. in both of the functions that use this, the bad 0 index
 * is either treated as an unreachable node, or never accessed since it can't be the location of a class
 */
pair<vector<int>, vector<int>> CampusCompass::getDijkstraMap(const int& source_loc) { // me when dijkstras
    //vector<int> locations(student_schedule[ufid].size(), -1); // i need to browse cppref more this is cool
    vector<int> dv(loc_name.size()+1, INT_MAX); // index is location, so ignoring 0 to make it match directly to loc ids
    vector<int> pv(loc_name.size()+1, -1);

    unordered_set<int> visited;
    dv[source_loc] = 0;
    for (int n = 1; n <= static_cast<int>(loc_name.size()); n++) { // Dijkstra's runs once per vertex, so 56 times here
        int next_index = -1;
        int min_value = INT_MAX;
        for (int i = 1; i < static_cast<int>(dv.size()); i++) { // same as the outer loop
            if (!visited.count(i) && dv[i] < min_value) { // skim out ones that are unreachable, since they will still be at dv = INT_MAX
                next_index = i;
                min_value = dv[i];
            }
        }
        if (next_index > 0 && validateLocation(next_index)) { // so we dont accidentally make an empty graph entry
            visited.insert(next_index);
            for (EdgeInfo edge : graph[next_index]) { // all adjacents, next index is "u" and the edge is "v"
                if (dv[next_index] + edge.time < dv[edge.to] && !visited.count(edge.to) && !edge.closed) {
                    dv[edge.to] = dv[next_index] + edge.time; // relaxing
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
/* This takes dijkstra's algothrms and does it for each class a student has, then formats it into a vector of times to be printed
 */
vector<string> CampusCompass::printShortestEdges(const int& ufid) {
    if (!validateUFID(ufid) || !validateEnrolled(ufid) || !validateLocation(student_info[ufid].second)) {
        return {{"Bad", "Read"}}; // should never be sent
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
/* This takes the minimum spanning cost from only the locations needed in dijkstra's shortest path,
 * found with the first while loop. This is implementing prims algorithm.
 */
int CampusCompass::printStudentZone(const int& ufid) { // me when prims
    if (!validateUFID(ufid) || !validateEnrolled(ufid)) {
        return -900; // because
    }
    auto dp = getDijkstraMap(student_info[ufid].second);
    unordered_set<int> subgraph;
    for (string class_code : student_schedule[ufid]) { // it's max locations + max classes - 1, which is constant at 56 + classes, so is this O(classes) worst case??? can't be since the MST is nearly always more than that.
        int locId = classes[class_code].second; // location of the class itself
        while (locId != -1 && !subgraph.count(locId) && dp.first[locId] < INT_MAX) { // adding all locations that make up the dijkstra's shortest path back to the student's dorm
            subgraph.insert(locId);
            locId = dp.second[locId]; // getting the next id in the chain
        }
    } // after this, the sub graph has all the location ids we need to MST
    unordered_set<int> primsIn;
    auto iter = subgraph.begin();
    primsIn.insert(*iter);
    subgraph.erase(*iter);
    int mst = 0;
    while (!subgraph.empty()) { // runs V times at worst, but one for each location in the MST
        EdgeInfo min_edge = EdgeInfo(-1,900);
        for (int loc : primsIn) { // finding minimum valid edge, O(E) of mst
            for (EdgeInfo edge : graph[loc]) { // this is finding the minimum edge that goes from a location in the set, to one outside of it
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

bool CampusCompass::validateEnrolled(const int& ufid) { // extremely necessary lol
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
        return this->loc_name.count(loc_id) && graph.count(loc_id);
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

bool CampusCompass::validateRegistered(const int& ufid, const string& class_code) {
    return classes.count(class_code) && student_schedule[ufid].count(class_code) && classes[class_code].first.count(ufid);
}




// Warehouse Inventory with Expiry Tracking (CS 216L project P30)
//
// Build (from the project folder):
//   g++ -std=c++17 -Wall src/*.cpp -o warehouse
// Run:
//   ./warehouse            (Windows: warehouse.exe)
//   ./warehouse <folder>   to use another data folder

#include <fstream>
#include <iostream>
#include "../include/AppError.h"
#include "../include/ConsoleUI.h"
#include "../include/Inventory.h"

// Finds the data folder whether the program is started from the project
// folder or from a sub-folder (for example an IDE's bin/ folder).
static std::string findDataFolder() {
    const char* candidates[3] = {"data", "../data", "../../data"};
    for (int i = 0; i < 3; i++) {
        std::ifstream test((std::string(candidates[i]) + "/products.csv").c_str());
        if (test) return candidates[i];
    }
    return "data";
}

int main(int argc, char* argv[]) {
    std::string folder = (argc > 1) ? std::string(argv[1]) : findDataFolder();

    Inventory inventory;
    std::cout << "Loading data from '" << folder << "' ...\n";
    LoadSummary s = inventory.load(folder);
    if (!s.foundFiles) {
        std::cout << "No products.csv found. Starting with an empty warehouse.\n";
        std::cout << "(Generate a dataset with the program in data/generator.cpp - see README.txt)\n";
    } else {
        std::cout << "Loaded " << s.products << " products, " << s.batches << " batches, " << s.movements
                  << " movements and " << s.alerts << " pending alerts.\n";
        if (s.skipped > 0) {
            std::cout << s.skipped << " invalid row(s) were skipped:\n";
            for (int i = 0; i < s.problems.size(); i++) std::cout << "  - " << s.problems[i] << "\n";
        }
    }
    int expired = inventory.runExpirySweep(nullptr);
    if (expired > 0)
        std::cout << "Expiry sweep: " << expired << " batch(es) had expired since the last run and were written off.\n";

    ConsoleUI ui(inventory, folder);
    try {
        ui.run();
    } catch (const InputClosed&) {
        std::cout << "\nInput closed.";
        ui.saveOnExit();
    }
    return 0;
}

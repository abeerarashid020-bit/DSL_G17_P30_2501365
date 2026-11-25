CS 216L DATA STRUCTURES LAB - SEMESTER PROJECT
P30  Warehouse Inventory with Expiry Tracking
==============================================================

Group      : G17 (individual)
Member     : Abeera Rashid   Reg ID 2501365   BSCS-3-B
Instructor : Mr. Shakir Hussain

GitHub repository : <paste the private repository link here>
Demo video        : <paste the Google Drive / unlisted YouTube link here>


1. FOLDERS
--------------------------------------------------------------
src/              all .cpp files (main.cpp is the entry point)
include/          all .h files, one class per data structure
data/             dataset (products.csv, batches.csv, movements.csv,
                  alerts.csv, config.txt) and the generator generator.cpp
docs/Report.pdf   project report
docs/screenshots/ one screenshot for every menu option
build.bat         build script for Windows
build.sh          build script for Linux / macOS


2. COMPILE (g++, C++17)
--------------------------------------------------------------
Open a terminal in the project folder (the folder that contains src/).

Windows:   build.bat
   or      g++ -std=c++17 -Wall src\*.cpp -o warehouse.exe

Linux:     ./build.sh
   or      g++ -std=c++17 -Wall src/*.cpp -o warehouse

Dataset generator:
           g++ -std=c++17 -Wall data/generator.cpp -o data/generator


3. RUN
--------------------------------------------------------------
Windows:   warehouse.exe
Linux:     ./warehouse

The program loads the files in data/ at start-up and saves them again
when you choose "0. Save and exit" (or menu 10 -> Save now).
To use another folder:  warehouse.exe path\to\folder

Main menu
   1  Product management (add, edit, remove, view, list)
   2  Stock in  (receive a batch; expiry date required for PERISHABLE)
   3  Stock out (FIFO queue for PERISHABLE/GENERAL, LIFO stack for STACKED_BIN)
   4  Barcode lookup               - hash table
   5  Search product by SKU        - AVL tree
   6  Next batch to expire         - min-heap
   7  Run expiry sweep
   8  Alerts (oldest first)        - queue
   9  Reports                      - our own merge sort
  10  Data and statistics (save, reload, load another folder, statistics)
  11  Settings (set a working date to demonstrate expiry)
  12  Run the 20 built-in self-tests
   0  Save and exit


4. DATASET
--------------------------------------------------------------
The included dataset has 1,200 products and 3,093 batches. It was made by
the generator; the same command always produces the same data:

   data/generator 1200 20261021 data

Arguments: number of products, random seed, output folder, and an
optional base date (YYYY-MM-DD, default = today). Expiry dates are
calculated from the base date, so run the command again on the day of
the demo to get a dataset whose batches are still in date.

A new dataset (for example one supplied by the instructor) can be used by
putting products.csv and batches.csv in a folder and either starting the
program with that folder name or using menu 10 -> 3. File formats:

   products.csv : sku,name,barcode,category,type,unit,unitPrice,reorderLevel
                  type = PERISHABLE, STACKED_BIN or GENERAL
   batches.csv  : batchId,sku,initialQty,remainingQty,receivedDate,
                  expiryDate,binLocation,status
                  dates = YYYY-MM-DD (expiryDate may be empty),
                  status = ACTIVE, DEPLETED, EXPIRED or DISCARDED

The header line is optional. Invalid rows are skipped and reported with
their line number; the program never crashes on a bad file.


5. NOTES
--------------------------------------------------------------
- No STL containers or algorithms are used. Only <iostream>, <fstream>,
  <string>, <cmath>, <ctime> and <cstdlib> are included.
- Every new has a matching delete; all classes that own memory have
  destructors. Checked with Valgrind: "All heap blocks were freed".
- Menu 12 runs the tests on a separate in-memory inventory and writes
  its own selftest_*.csv files, so the real data files are not changed.

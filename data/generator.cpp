// Dataset generator for the Warehouse Inventory project.
//
// Build:  g++ -std=c++17 -Wall data/generator.cpp -o data/generator
// Run  :  data/generator [products] [seed] [folder] [base-date]
//         defaults: 1200 products, seed 20261021, folder "data", base date = today
// Example: data/generator 1200 20261021 data
//
// It writes products.csv, batches.csv (about 2.5 batches per product),
// an empty movements.csv and alerts.csv, and config.txt. The same seed always
// gives the same data. Products are written in shuffled order so the AVL tree
// is not built from sorted input.

#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>

// ---------------------------------------------------------------- random numbers
// Small linear congruential generator, so results are the same on every PC.
static unsigned long long rngState = 1;

static int randomInt(int low, int high) {      // inclusive range
    rngState = rngState * 6364136223846793005ULL + 1442695040888963407ULL;
    unsigned long long r = (rngState >> 33) % (unsigned long long)(high - low + 1);
    return low + (int)r;
}

// ---------------------------------------------------------------- dates
static long toDays(int y, int m, int d) {          // same algorithm as Date.cpp
    int year = (m <= 2) ? y - 1 : y;
    long era = (year >= 0 ? year : year - 399) / 400;
    long yoe = year - era * 400;
    long mp = (m + 9) % 12;
    long doy = (153 * mp + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static std::string fromDays(long z) {
    z += 719468;
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    int day = (int)(doy - (153 * mp + 2) / 5 + 1);
    int month = (int)(mp < 10 ? mp + 3 : mp - 9);
    int year = (int)(yoe + era * 400 + (month <= 2 ? 1 : 0));
    std::string s = std::to_string(year) + (month < 10 ? "-0" : "-") + std::to_string(month) +
                    (day < 10 ? "-0" : "-") + std::to_string(day);
    return s;
}

static std::string padNumber(long long n, int width) {
    std::string s = std::to_string(n);
    while ((int)s.length() < width) s = "0" + s;
    return s;
}

// EAN-13 check digit for a 12-digit string.
static char checkDigit(const std::string& twelve) {
    int sum = 0;
    for (int i = 0; i < 12; i++) sum += (twelve[i] - '0') * (i % 2 == 0 ? 1 : 3);
    return (char)('0' + (10 - sum % 10) % 10);
}

// ---------------------------------------------------------------- catalogue data
struct Category {
    const char* name;
    const char* code;
    const char* type;        // PERISHABLE, STACKED_BIN or GENERAL
    int minLife, maxLife;    // shelf life in days (0 = no expiry)
    const char* unit;
    double minPrice, maxPrice;
    const char* items[8];
    const char* sizes[4];
};

static const Category CATEGORIES[10] = {
    {"Dairy", "DAI", "PERISHABLE", 7, 45, "pcs", 0.8, 6.0,
     {"Milk", "Yogurt", "Cheddar Cheese", "Butter", "Cream", "Laban", "Paneer", "Lassi"}, {"250g", "500ml", "1L", "1kg"}},
    {"Bakery", "BAK", "PERISHABLE", 4, 20, "pcs", 0.5, 4.0,
     {"White Bread", "Brown Bread", "Burger Bun", "Rusk", "Sponge Cake", "Croissant", "Naan Pack", "Muffin"},
     {"Small", "Large", "Pack of 6", "Family"}},
    {"Produce", "PRO", "PERISHABLE", 5, 30, "kg", 0.4, 5.0,
     {"Apples", "Bananas", "Tomatoes", "Onions", "Potatoes", "Oranges", "Carrots", "Spinach"},
     {"Grade A", "Grade B", "Organic", "Local"}},
    {"Meat", "MEA", "PERISHABLE", 3, 20, "kg", 3.0, 15.0,
     {"Chicken Breast", "Chicken Whole", "Mutton", "Beef Mince", "Fish Fillet", "Prawns", "Sausages", "Kebabs"},
     {"Fresh", "Frozen", "Marinated", "Boneless"}},
    {"Pharmacy", "PHA", "GENERAL", 180, 900, "box", 0.5, 12.0,
     {"Paracetamol 500mg", "Ibuprofen 200mg", "Vitamin C", "Cough Syrup", "ORS Sachets", "Antacid", "Bandages",
      "Antiseptic"},
     {"10s", "20s", "50s", "100ml"}},
    {"Grocery", "GRO", "GENERAL", 120, 720, "bag", 0.7, 9.0,
     {"Basmati Rice", "Wheat Flour", "Sugar", "Red Lentils", "Chickpeas", "Black Tea", "Salt", "Cooking Oil"},
     {"1kg", "2kg", "5kg", "10kg"}},
    {"Beverages", "BEV", "GENERAL", 90, 540, "pcs", 0.3, 3.5,
     {"Mineral Water", "Orange Juice", "Mango Juice", "Cola", "Lemon Soda", "Iced Tea", "Energy Drink", "Milk Shake"},
     {"250ml", "500ml", "1.5L", "Pack of 12"}},
    {"Packaging", "PCK", "STACKED_BIN", 0, 0, "pcs", 0.2, 8.0,
     {"Cardboard Box", "Plastic Crate", "Pallet Wrap", "Bubble Wrap Roll", "Shipping Bag", "Wooden Pallet",
      "Foam Sheet", "Tape Roll"},
     {"Small", "Medium", "Large", "XL"}},
    {"Hardware", "HRD", "STACKED_BIN", 0, 0, "pcs", 1.0, 40.0,
     {"Cement Bag", "Floor Tile", "Steel Rod", "PVC Pipe", "Paint Bucket", "Brick Pack", "Plywood Sheet",
      "Gypsum Board"},
     {"Standard", "Heavy", "12mm", "20L"}},
    {"Cleaning", "CLN", "GENERAL", 0, 0, "pcs", 0.5, 7.0,
     {"Detergent Powder", "Dish Soap", "Floor Cleaner", "Glass Cleaner", "Bleach", "Hand Wash", "Sponges",
      "Garbage Bags"},
     {"500ml", "1L", "2kg", "Pack of 3"}},
};

static const char* BRANDS[8] = {"Alpine", "Sunrise", "GreenField", "Royal", "Crescent", "Indus", "Margalla", "Silverline"};

static std::string money(double v) {
    long long cents = (long long)(v * 100 + 0.5);
    return std::to_string(cents / 100) + "." + padNumber(cents % 100, 2);
}

int main(int argc, char* argv[]) {
    int count = 1200;
    unsigned long long seed = 20261021ULL;
    std::string folder = "data";

    std::time_t now = std::time(nullptr);
    std::tm* t = std::localtime(&now);
    long base = toDays(t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);

    if (argc > 1) count = std::atoi(argv[1]);
    if (argc > 2) seed = (unsigned long long)std::strtoull(argv[2], nullptr, 10);
    if (argc > 3) folder = argv[3];
    if (argc > 4) {
        std::string d = argv[4];
        if (d.length() == 10) base = toDays(std::atoi(d.substr(0, 4).c_str()), std::atoi(d.substr(5, 2).c_str()),
                                            std::atoi(d.substr(8, 2).c_str()));
    }
    if (count < 1 || count > 99999) {
        std::cout << "Product count must be between 1 and 99999.\n";
        return 1;
    }
    rngState = seed;

    std::ofstream prod((folder + "/products.csv").c_str());
    std::ofstream bat((folder + "/batches.csv").c_str());
    std::ofstream mov((folder + "/movements.csv").c_str());
    std::ofstream alr((folder + "/alerts.csv").c_str());
    std::ofstream cfg((folder + "/config.txt").c_str());
    if (!prod || !bat || !mov || !alr || !cfg) {
        std::cout << "Cannot write to folder '" << folder << "'.\n";
        return 1;
    }

    // shuffled product order (Fisher-Yates) so SKUs are not inserted sorted
    int* order = new int[count];
    for (int i = 0; i < count; i++) order[i] = i;
    for (int i = count - 1; i > 0; i--) {
        int j = randomInt(0, i);
        int tmp = order[i];
        order[i] = order[j];
        order[j] = tmp;
    }

    prod << "sku,name,barcode,category,type,unit,unitPrice,reorderLevel\n";
    bat << "batchId,sku,initialQty,remainingQty,receivedDate,expiryDate,binLocation,status\n";
    mov << "movementId,type,sku,batchId,qty,timestamp,note\n";
    alr << "alertId,type,sku,batchId,message,createdAt\n";

    int batchNumber = 1;
    int lowStock = 0;
    for (int k = 0; k < count; k++) {
        int i = order[k];
        const Category& c = CATEGORIES[i % 10];
        // unique SKU and barcode: multiplying by a number with no common factor
        // with 10^5 (or 10^10) visits every value once
        long long skuNumber = ((long long)i * 7919 + 13) % 100000;
        std::string sku = std::string(c.code) + "-" + padNumber(skuNumber, 5);
        std::string twelve = "89" + padNumber(((long long)i * 104729LL + 7) % 10000000000LL, 10);
        std::string barcode = twelve + checkDigit(twelve);
        std::string name = std::string(BRANDS[randomInt(0, 7)]) + " " + c.items[randomInt(0, 7)] + " " +
                           c.sizes[randomInt(0, 3)];
        double price = c.minPrice + (c.maxPrice - c.minPrice) * randomInt(0, 1000) / 1000.0;
        int reorder = randomInt(2, 15) * 10;
        prod << sku << ',' << name << ',' << barcode << ',' << c.name << ',' << c.type << ',' << c.unit << ','
             << money(price) << ',' << reorder << '\n';

        // 1 to 4 batches, received on increasing dates in the last 60 days
        int batches = randomInt(1, 4);
        bool makeLow = randomInt(1, 100) <= 8;            // about 8% of products end up low on stock
        if (makeLow) lowStock++;
        long received = base - randomInt(40, 60);
        for (int b = 0; b < batches; b++) {
            received += randomInt(1, 10);
            if (received > base) received = base;
            int initial = randomInt(2, 50) * 10;
            int remaining = initial;
            std::string status = "ACTIVE";
            if (b < batches - 1 && randomInt(1, 100) <= 35) {   // some older batches already used up
                remaining = 0;
                status = "DEPLETED";
            } else if (b == 0 && randomInt(1, 100) <= 40) {
                remaining = initial * randomInt(20, 90) / 100;    // partly used
            }
            if (makeLow && status == "ACTIVE") remaining = randomInt(0, reorder / 2 + 1) / batches;
            if (remaining > initial) remaining = initial;
            if (status == "ACTIVE" && remaining == 0) status = "DEPLETED";

            std::string expiry = "";
            if (c.maxLife > 0) {
                long exp;
                int roll = randomInt(1, 100);
                if (std::string(c.type) == "PERISHABLE" && roll <= 3) exp = base - randomInt(1, 3);   // already expired
                else if (roll <= 12) exp = base + randomInt(0, 7);                                    // expiring soon
                else if (std::string(c.type) == "PERISHABLE") exp = base + randomInt(c.minLife, c.maxLife);   // still in date
                else exp = received + randomInt(c.minLife, c.maxLife);
                if (exp <= received) exp = received + 1;
                expiry = fromDays(exp);
            }
            std::string bin = std::string(1, (char)('A' + randomInt(0, 7))) + padNumber(randomInt(1, 40), 2) + "-" +
                              std::to_string(randomInt(1, 5));
            bat << "B" << padNumber(batchNumber++, 6) << ',' << sku << ',' << initial << ',' << remaining << ','
                << fromDays(received) << ',' << expiry << ',' << bin << ',' << status << '\n';
        }
    }
    delete[] order;

    cfg << "nextBatchNumber=" << batchNumber << "\nnextMovementNumber=1\nnextAlertNumber=1\nsimulatedDate=\n";
    std::cout << "Generated " << count << " products and " << (batchNumber - 1) << " batches in '" << folder
              << "' (base date " << fromDays(base) << ", about " << lowStock << " low-stock products).\n";
    return 0;
}

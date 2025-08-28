#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include <algorithm>
#include <cmath>
#include <stdexcept>

using namespace std;

// Simple JSON parser for this specific format
map<string, map<string, string>> parseSimpleJSON(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        throw runtime_error("Cannot open file: " + filename);
    }

    map<string, map<string, string>> result;
    string line;
    string current_key;
    map<string, string> current_obj;

    while (getline(file, line)) {
        // Remove whitespace and quotes
        line.erase(remove(line.begin(), line.end(), ' '), line.end());
        line.erase(remove(line.begin(), line.end(), '\"'), line.end());
        line.erase(remove(line.begin(), line.end(), '\t'), line.end());

        if (line.empty() || line == "{" || line == "}") continue;

        if (line.find(":") != string::npos) {
            size_t colon_pos = line.find(":");
            string key = line.substr(0, colon_pos);
            string value = line.substr(colon_pos + 1);

            if (value == "{") {
                // Start of new object
                if (!current_key.empty()) {
                    result[current_key] = current_obj;
                }
                current_key = key;
                current_obj.clear();
            } else if (value == "}," || value == "}") {
                // End of current object
                if (!current_key.empty()) {
                    result[current_key] = current_obj;
                    current_key.clear();
                }
            } else {
                // Key-value pair within object
                if (value.back() == ',') value.pop_back();
                current_obj[key] = value;
            }
        }
    }

    // Add the last object
    if (!current_key.empty()) {
        result[current_key] = current_obj;
    }

    return result;
}

class BaseConverter {
public:
    static long long convertToDecimal(const string& value, int base) {
        if (base < 2 || base > 36) {
            throw invalid_argument("Base must be between 2 and 36");
        }
        
        long long result = 0;
        for (char c : value) {
            int digit = charToDigit(c);
            if (digit >= base) {
                throw invalid_argument("Digit '" + string(1, c) + "' is invalid for base " + to_string(base));
            }
            result = result * base + digit;
        }
        return result;
    }

private:
    static int charToDigit(char c) {
        if (c >= '0' && c <= '9') {
            return c - '0';
        } else if (c >= 'a' && c <= 'z') {
            return 10 + (c - 'a');
        } else if (c >= 'A' && c <= 'Z') {
            return 10 + (c - 'A');
        }
        throw invalid_argument("Invalid character: " + string(1, c));
    }
};

class LagrangeInterpolation {
private:
    vector<long long> x_values;
    vector<long long> y_values;

public:
    LagrangeInterpolation(const vector<long long>& x, const vector<long long>& y) 
        : x_values(x), y_values(y) {
        if (x.size() != y.size()) {
            throw invalid_argument("x and y arrays must have the same size");
        }
        if (x.size() < 2) {
            throw invalid_argument("At least 2 data points required");
        }
    }

    long long getSecretConstant() {
        long long result = 0;
        int n = x_values.size();

        for (int i = 0; i < n; i++) {
            long long term = y_values[i];
            for (int j = 0; j < n; j++) {
                if (i != j) {
                    term *= (-x_values[j]);
                    term /= (x_values[i] - x_values[j]);
                }
            }
            result += term;
        }

        return result;
    }

    vector<long long> getPolynomialCoefficients() {
        int n = x_values.size();
        vector<long long> coefficients(n, 0);
        
        for (int i = 0; i < n; i++) {
            vector<long long> term(n, 0);
            term[0] = 1;
            long long denominator = 1;
            
            for (int j = 0; j < n; j++) {
                if (i != j) {
                    // Multiply by (x - x_j)
                    vector<long long> new_term(n, 0);
                    for (int k = 0; k < n - 1; k++) {
                        new_term[k + 1] += term[k];
                        new_term[k] -= x_values[j] * term[k];
                    }
                    term = new_term;
                    denominator *= (x_values[i] - x_values[j]);
                }
            }
            
            // Scale by y_i / denominator
            for (int k = 0; k < n; k++) {
                coefficients[k] += y_values[i] * term[k] / denominator;
            }
        }
        
        return coefficients;
    }
};

int main() {
    try {
        string filename;
        cout << "Enter JSON filename: ";
        cin >> filename;

        // Parse the JSON file
        auto data = parseSimpleJSON(filename);

        // Extract n and k
        int n = stoi(data["keys"]["n"]);
        int k = stoi(data["keys"]["k"]);

        cout << "n = " << n << ", k = " << k << endl;

        // Extract and decode points
        vector<pair<long long, long long>> points;
        for (const auto& item : data) {
            if (item.first == "keys") continue;
            
            try {
                long long x = stoll(item.first);
                int base = stoi(item.second.at("base"));
                string value = item.second.at("value");
                
                long long y = BaseConverter::convertToDecimal(value, base);
                points.emplace_back(x, y);
                
                cout << "Point " << x << ": base " << base << " value '" << value << "' -> " << y << endl;
            } catch (const exception& e) {
                cerr << "Warning: Skipping point " << item.first << ": " << e.what() << endl;
            }
        }

        // Sort points by x
        sort(points.begin(), points.end());

        cout << "\nAll decoded points:" << endl;
        for (const auto& p : points) {
            cout << "(" << p.first << ", " << p.second << ")" << endl;
        }

        // Use first k points
        if (points.size() < k) {
            throw runtime_error("Not enough points. Need " + to_string(k) + ", but only have " + to_string(points.size()));
        }

        vector<long long> x_vals, y_vals;
        for (int i = 0; i < k; i++) {
            x_vals.push_back(points[i].first);
            y_vals.push_back(points[i].second);
        }

        cout << "\nUsing first " << k << " points:" << endl;
        for (int i = 0; i < k; i++) {
            cout << "(" << x_vals[i] << ", " << y_vals[i] << ")" << endl;
        }

        // Perform interpolation
        LagrangeInterpolation interpolator(x_vals, y_vals);
        long long secret = interpolator.getSecretConstant();

        cout << "\n=== RESULT ===" << endl;
        cout << "Secret constant (c) = " << secret << endl;

        // Optional: Show full polynomial
        auto coefficients = interpolator.getPolynomialCoefficients();
        cout << "\nPolynomial coefficients:" << endl;
        cout << "P(x) = ";
        for (int i = 0; i < coefficients.size(); i++) {
            if (i > 0) cout << " + ";
            cout << coefficients[i];
            if (i > 0) cout << "x";
            if (i > 1) cout << "^" << i;
        }
        cout << endl;

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

struct DetectionResults {
    int TruePositive;
    int FalsePositive;
    int FalseNegative;
};

vector<double> readCSVData(const string& filename, int range) {
    ifstream reader(filename);
    if(!reader.is_open()) {
        cerr << "Error: Cannot open file: " << filename << endl;
        exit(1);
    }

    vector<double> signal(range);
    string temp;

    getline(reader, temp);
    getline(reader, temp);

    int i = 0;
    while(reader.good() && i < range) {
        getline(reader, temp, ',');
        getline(reader, temp);
        try {
            signal[i] = stof(temp) * 200;
        } catch(const invalid_argument&) {
            cerr << "Error: Invalid value at row " << i << endl;
            exit(1);
        }
        i++;
    }
    reader.close();
    return signal;
}

vector<double> differentiateSignal(const vector<double>& raw, int range) {
    vector<double> differentiated(raw);
    for(int i = 0; i < range - 7; i++) {
        differentiated[i] = raw[i] - raw[i + 7];
    }
    return differentiated;
}

vector<double> movingAverage(const vector<double>& differentiated, int range) {
    vector<double> smoothed(differentiated);
    for(int j = 8; j < range; j++) {
        double sum = 0;
        for(int i = j - 8; i < j; i++) {
            sum += differentiated[i];
        }
        smoothed[j] = sum / 8.0;
    }
    return smoothed;
}

vector<double> squareSignal(const vector<double>& smoothed, int range) {
    vector<double> squared(range);
    for(int i = 0; i < range; i++) {
        squared[i] = smoothed[i] * smoothed[i];
    }
    return squared;
}

void detectQRS(const vector<double>& squared, int initial_samples, int range,
               vector<double>& peaks, vector<int>& qrs_indices) {
    int state = 3;
    const int window_search = 94;
    const int window_refractory = 72;
    int counter = 0;
    double decay = 0.98165;
    double threshold = squared[initial_samples];
    double local_max_value = 0.0;
    int local_max_index = 0;

    double max = 0;
    int index = 0;
    for(int i = 0; i < initial_samples; i++) {
        if(squared[i] > max) {
            max = squared[i];
            index = i;
        }
    }

    peaks.push_back(max);
    qrs_indices.push_back(index);

    for(int i = initial_samples; i < range; i++) {
        switch(state) {
            case 1:
                if(squared[i] > local_max_value) {
                    local_max_value = squared[i];
                    local_max_index = i;
                }
                counter++;
                if(counter >= window_search) {
                    peaks.push_back(local_max_value);
                    qrs_indices.push_back(local_max_index);
                    threshold = local_max_value;
                    state = 2;
                    counter = 0;
                    local_max_value = 0.0;
                }
                break;
            case 2:
                counter++;
                if(counter >= window_refractory) {
                    counter = 0;
                    state = 3;
                }
                break;
            case 3:
                threshold *= decay;
                if(squared[i] > threshold) {
                    local_max_value = squared[i];
                    local_max_index = i;
                    state = 1;
                    counter = 0;
                }
                break;
        }
    }
}

vector<int> readAnnotations(const string& filename, int max_count) {
    ifstream reader(filename);
    if(!reader.is_open()) {
        cerr << "Error: Cannot open file: " << filename << endl;
        exit(1);
    }

    vector<int> annotations;
    string temp;

    for(int i = 0; reader.good() && i < max_count; i++) {
        getline(reader, temp, ',');
        try {
            annotations.push_back(stoi(temp));
        } catch(const invalid_argument&) {
            cerr << "Error: Invalid annotation at row " << i << endl;
            exit(1);
        }
        getline(reader, temp);
    }
    reader.close();
    return annotations;
}

DetectionResults compareResults(const vector<int>& qrs_indices, const vector<int>& annotations,
                                 int tolerance) {
    DetectionResults results = {0, 0, 0};
    vector<bool> matched(qrs_indices.size(), false);

    for(int j = 0; j < (int)annotations.size(); j++) {
        int best_idx = -1;
        int best_distance = tolerance + 1;

        for(int i = 0; i < (int)qrs_indices.size(); i++) {
            if(!matched[i]) {
                int distance = abs(qrs_indices[i] - annotations[j]);
                if(distance < best_distance) {
                    best_distance = distance;
                    best_idx = i;
                }
            }
        }

        if(best_idx != -1 && best_distance <= tolerance) {
            results.TruePositive++;
            matched[best_idx] = true;
        } else {
            results.FalseNegative++;
        }
    }

    for(int i = 0; i < (int)qrs_indices.size(); i++) {
        if(!matched[i]) {
            results.FalsePositive++;
        }
    }

    return results;
}

int main(int argc, char* argv[])
{
    if(argc < 3) {
        cerr << "Usage: " << argv[0] << " <samples.csv> <annotations.txt> [num_samples] [num_annotations]" << endl;
        cerr << "Example: " << argv[0] << " samples_112.csv annotations_112m.txt 650000 2550" << endl;
        return 1;
    }

    const string samples_file     = argv[1];
    const string annotations_file = argv[2];
    const int range               = (argc >= 4) ? stoi(argv[3]) : 650000;
    const int max_annotations     = (argc >= 5) ? stoi(argv[4]) : 2550;
    const int initial_samples     = 1080;

    vector<double> raw_signal    = readCSVData(samples_file, range);
    vector<double> differentiated = differentiateSignal(raw_signal, range);
    vector<double> smoothed       = movingAverage(differentiated, range);
    vector<double> squared        = squareSignal(smoothed, range);

    vector<double> peaks;
    vector<int> qrs_indices;
    detectQRS(squared, initial_samples, range, peaks, qrs_indices);
    cout << "Znalezionych QRS: " << qrs_indices.size() << endl;

    vector<int> annotations = readAnnotations(annotations_file, max_annotations);
    cout << "Adnotacji: " << annotations.size() << endl;

    DetectionResults results = compareResults(qrs_indices, annotations, 50);

    cout << "True Positive:  " << results.TruePositive << endl;
    cout << "False Positive: " << results.FalsePositive << endl;
    cout << "False Negative: " << results.FalseNegative << endl;

    return 0;
}
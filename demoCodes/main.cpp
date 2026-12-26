#include "../xTree.cpp"
#include <iostream>
#include <string>
#include <chrono>
#include <thread>

int main() {
    xTree tree;  // constructor renders bg + tree + 3 demo LEDs

    // Just add some LEDs on top - no re-rendering of the tree
    tree.addLedAtPosition(10, 10, "#ffff00");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    tree.addLedAtPosition(15, 25, "#ff00ff");
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    tree.addLedAtPosition(5, 5, "#00ffff");
    tree.addLedAtPosition(5, 8, "#ff0000");
    tree.addLedAtPosition(5, 11, "#00ff00");
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));

    // Clear all LEDs (this one does call render(), that's its job)
    tree.clearAllLeds();

    return 0;
}
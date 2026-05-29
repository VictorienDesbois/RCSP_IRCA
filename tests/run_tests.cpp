#include "tests.hpp"



int main() {
    disp_heuristic_test_1();
    disp_heuristic_test_2();
    disp_heuristic_test_3();
    LOG_INFO("Heuristic tests: Success");

    bucket_queue_test_1();
    bucket_queue_test_2();
    LOG_INFO("Bucket queue tests: Success");

    LOG_INFO("All tests passed");

    return 0;
}
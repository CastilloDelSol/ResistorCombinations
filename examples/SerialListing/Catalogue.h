#pragma once
#include <ResistorCombinations.h>
using resistor::Resistor;

const double tol_percent = 0.1;
const double tc_ppm = 15.0;
const double Rmin = 7400;
const double Rmax = 12000;
const double tol_each = tol_percent;
const double tc_each = tc_ppm;

const Resistor resistors[] = {
    {10, tol_each, tc_each}, {51.1, tol_each, tc_each}, {90.9, tol_each, tc_each},
    {100, tol_each, tc_each}, {121, tol_each, tc_each}, {150, tol_each, tc_each},
    {200, tol_each, tc_each}, {220, tol_each, tc_each}, {249, tol_each, tc_each},
    {499, tol_each, tc_each}, {590, tol_each, tc_each}, {1500, tol_each, tc_each},
    {2000, tol_each, tc_each}, {2210, tol_each, tc_each}, {2490, tol_each, tc_each},
    {3010, tol_each, tc_each}, {3320, tol_each, tc_each}, {5110, tol_each, tc_each},
    {7500, tol_each, tc_each}, {10000, tol_each, tc_each}, {10200, tol_each, tc_each},
    {12100, tol_each, tc_each}, {14000, tol_each, tc_each}, {24900, tol_each, tc_each},
    {100000, tol_each, tc_each}, {150000, tol_each, tc_each}, {511000, tol_each, tc_each}
};


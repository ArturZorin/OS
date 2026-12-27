#ifndef CONTRACTS_H
#define CONTRACTS_H

#ifdef LAB_EXPORTS
  #define LAB_API __declspec(dllexport)
#else
  #define LAB_API __declspec(dllimport)
#endif

LAB_API float sin_integral(float a, float b, float e);
LAB_API float area(float a, float b);

#endif

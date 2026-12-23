/*
 * File: ain_controller.c
 *
 * Code generated for Simulink model 'ain_controller'.
 *
 * Model version                  : 1.1
 * Simulink Coder version         : 25.2 (R2025b) 28-Jul-2025
 * C/C++ source code generated on : Wed Dec 23 17:27:53 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: Intel->x86-64 (Windows64)
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include "ain_controller.h"
#include <math.h>
#include "rtwtypes.h"

/* Block states (default storage) */
DW_ain_controller_T ain_controller_DW;

/* External inputs (root inport signals with default storage) */
ExtU_ain_controller_T ain_controller_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_ain_controller_T ain_controller_Y;

/* Real-time model */
static RT_MODEL_ain_controller_T ain_controller_M_;
RT_MODEL_ain_controller_T *const ain_controller_M = &ain_controller_M_;

/* Model step function */
void ain_controller_step(void)
{
  real_T a;
  real_T angle;

  /* MATLAB Function: '<Root>/SPWM' incorporates:
   *  Constant: '<Root>/SampleTime'
   *  Inport: '<Root>/fHz'
   *  Inport: '<Root>/m'
   */
  angle = 6.2831853071795862 * ain_controller_DW.phase;
  a = 0.5 * fmin(fmax(ain_controller_U.m, 0.0), 1.0);
  ain_controller_DW.phase += 0.001 * fmin(fmax(ain_controller_U.fHz, 0.0), 50.0);
  if (ain_controller_DW.phase >= 1.0) {
    ain_controller_DW.phase--;
  }

  /* Outport: '<Root>/dA' incorporates:
   *  MATLAB Function: '<Root>/SPWM'
   */
  ain_controller_Y.dA = a * sin(angle) + 0.5;

  /* Outport: '<Root>/dB' incorporates:
   *  MATLAB Function: '<Root>/SPWM'
   */
  ain_controller_Y.dB = sin(angle - 2.0943951023931953) * a + 0.5;

  /* Outport: '<Root>/dC' incorporates:
   *  MATLAB Function: '<Root>/SPWM'
   */
  ain_controller_Y.dC = sin(angle + 2.0943951023931953) * a + 0.5;
}

/* Model initialize function */
void ain_controller_initialize(void)
{
  /* (no initialization code required) */
}

/* Model terminate function */
void ain_controller_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */

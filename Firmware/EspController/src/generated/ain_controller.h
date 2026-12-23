/*
 * File: ain_controller.h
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

#ifndef ain_controller_h_
#define ain_controller_h_
#ifndef ain_controller_COMMON_INCLUDES_
#define ain_controller_COMMON_INCLUDES_
#include "rtwtypes.h"
#include "math.h"
#endif                                 /* ain_controller_COMMON_INCLUDES_ */

#include "ain_controller_types.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Block states (default storage) for system '<Root>' */
typedef struct {
  real_T phase;                        /* '<Root>/SPWM' */
} DW_ain_controller_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  real_T fHz;                          /* '<Root>/fHz' */
  real_T m;                            /* '<Root>/m' */
} ExtU_ain_controller_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  real_T dA;                           /* '<Root>/dA' */
  real_T dB;                           /* '<Root>/dB' */
  real_T dC;                           /* '<Root>/dC' */
} ExtY_ain_controller_T;

/* Real-time Model Data Structure */
struct tag_RTM_ain_controller_T {
  const char_T * volatile errorStatus;
};

/* Block states (default storage) */
extern DW_ain_controller_T ain_controller_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_ain_controller_T ain_controller_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_ain_controller_T ain_controller_Y;

/* Model entry point functions */
extern void ain_controller_initialize(void);
extern void ain_controller_step(void);
extern void ain_controller_terminate(void);

/* Real-time Model object */
extern RT_MODEL_ain_controller_T *const ain_controller_M;

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Use the MATLAB hilite_system command to trace the generated code back
 * to the model.  For example,
 *
 * hilite_system('<S3>')    - opens system 3
 * hilite_system('<S3>/Kp') - opens and selects block Kp which resides in S3
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'ain_controller'
 * '<S1>'   : 'ain_controller/SPWM'
 */
#endif                                 /* ain_controller_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */

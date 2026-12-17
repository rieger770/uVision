#ifndef DISPLAY_H
#define DISPLAY_H


#include <stdint.h>

#define DISPLAY_SOFTKEY_COUNT  4

#define DISPLAY_ERROR_INVALID_ID        1 // The id is not in 0 to DISPLAY_SOFTKEY_COUNT - 1.
#define DISPLAY_ERROR_INVALID_ARGUMENT  2 // The text or the callback is a null pointer.
#define DISPLAY_ERROR_NOT_REGISTERED    3 // No softkey has been set with this id.
#define DISPLAY_ERROR_LCD               4 // The Lcd module returned an error.
#define DISPLAY_ERROR_TSC               5 // The Tsc module returned an error.


/*******************************************************************************
  Function pointer type used for softkey callbacks.
  id: the id of the softkey.
*******************************************************************************/
typedef void (*SoftkeyCallback_t)(int id);


/*******************************************************************************
  Displays and registers a softkey. The softkey is enabled afterwards.
  id: the id of the softkey (0 to DISPLAY_SOFTKEY_COUNT - 1).
  x, y, width, height: the rectangular area used for the softkey.
  text: a zero-terminated string which is displayed inside the softkey.
  callback: a pointer to the function which is called when the softkey
    is touched.
  returns: Zero on success, an error code otherwise.
  If the id is already in use, the softkey is replaced.
*******************************************************************************/
int Display_SetSoftkey(
  int id,
  uint16_t x,
  uint16_t y,
  uint16_t width,
  uint16_t height,
  char const * text,
  SoftkeyCallback_t callback);

/*******************************************************************************
  Disables the softkey with the specified id.
  returns: Zero on success, an error code otherwise.
*******************************************************************************/
int Display_DisableSoftkey(int id);

/*******************************************************************************
  Enables the softkey with the specified id.
  returns: Zero on success, an error code otherwise.
*******************************************************************************/
int Display_EnableSoftkey(int id);

/*******************************************************************************
  Checks if a softkey is touched and calls the registered callback function.
  returns: Zero on success, an error code otherwise.
*******************************************************************************/
int Display_CheckSoftkeys(void);


#endif // DISPLAY_H

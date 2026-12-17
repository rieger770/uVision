// Include module header files.
#include "Display.h"
#include "Lcd.h"
#include "Tsc.h"

// Include C standard library header files.
#include <stdbool.h>
#include <stddef.h>


/*******************************************************************************
  Private definitions
*******************************************************************************/

// Number of TSC samples which are averaged for one touch position.
#define DISPLAY_TSC_SAMPLES   16U

// Width of the softkey border in pixels.
#define DISPLAY_BORDER_WIDTH   2U

// Font used for the softkey text.
#define DISPLAY_FONT          (&Consolas)

// Stored information of a single softkey.
typedef struct Display_Softkey_s {
  uint16_t          X;
  uint16_t          Y;
  uint16_t          Width;
  uint16_t          Height;
  char const *      Text;
  SoftkeyCallback_t Callback;
  bool              Registered; // Display_SetSoftkey has been called for this id.
  bool              Enabled;    // The callback is called when the softkey is touched.
} Display_Softkey_t;

// Colors of an enabled softkey (light blue with blue border, black text).
static RGB565_t const ENABLED_FILL    = { .R = 26, .G = 55, .B = 31 };
static RGB565_t const ENABLED_BORDER  = { .R = 12, .G = 30, .B = 24 };
static RGB565_t const ENABLED_TEXT    = { .R = 0,  .G = 0,  .B = 0  };

// Colors of a disabled softkey (light grey with grey border, grey text).
static RGB565_t const DISABLED_FILL   = { .R = 26, .G = 52, .B = 26 };
static RGB565_t const DISABLED_BORDER = { .R = 16, .G = 32, .B = 16 };
static RGB565_t const DISABLED_TEXT   = { .R = 16, .G = 32, .B = 16 };


/*******************************************************************************
  Private variables
*******************************************************************************/

static Display_Softkey_t Display_Softkeys[DISPLAY_SOFTKEY_COUNT];

// True while a touch is detected. A callback is only called when a new touch
// starts, so the touch must be released before the next callback is called.
static bool Display_WasTouched = false;


/*******************************************************************************
  Private functions
*******************************************************************************/

static bool Display_IsValidId(int id)
{
  return (id >= 0) && (id < DISPLAY_SOFTKEY_COUNT);
}

// Returns the width of the text in pixels when printed with DISPLAY_FONT.
static uint16_t Display_GetTextWidth(char const * text)
{
  uint16_t width = 0;

  for(; *text != '\0'; text++)
  {
    // The font only contains the printable ASCII characters.
    if((*text < ' ') || (*text > '~'))
    {
      continue;
    }

    Glyph_t const * glyph = DISPLAY_FONT->GetGlyph(*text);
    if(glyph != NULL)
    {
      width += glyph->Width;
    }
  }

  return width;
}

// Draws the softkey with the colors which match its enabled state.
static int Display_DrawSoftkey(Display_Softkey_t const * softkey)
{
  RGB565_t fill   = softkey->Enabled ? ENABLED_FILL   : DISABLED_FILL;
  RGB565_t border = softkey->Enabled ? ENABLED_BORDER : DISABLED_BORDER;
  RGB565_t text   = softkey->Enabled ? ENABLED_TEXT   : DISABLED_TEXT;

  int error = 0;

  // Border: fill the whole area, then the inner area with the fill color.
  error |= Lcd_FillRectangle(softkey->X, softkey->Y,
                             softkey->Width, softkey->Height, border);

  if((softkey->Width > 2U * DISPLAY_BORDER_WIDTH) &&
     (softkey->Height > 2U * DISPLAY_BORDER_WIDTH))
  {
    error |= Lcd_FillRectangle(softkey->X + DISPLAY_BORDER_WIDTH,
                               softkey->Y + DISPLAY_BORDER_WIDTH,
                               softkey->Width  - 2U * DISPLAY_BORDER_WIDTH,
                               softkey->Height - 2U * DISPLAY_BORDER_WIDTH,
                               fill);
  }

  // Text: centered inside the softkey. If it does not fit, it starts at the
  // left / upper edge of the softkey.
  uint16_t textWidth  = Display_GetTextWidth(softkey->Text);
  uint16_t textHeight = DISPLAY_FONT->LineHeight;

  uint16_t textX = softkey->X;
  uint16_t textY = softkey->Y;

  if(textWidth < softkey->Width)
  {
    textX += (softkey->Width - textWidth) / 2U;
  }
  if(textHeight < softkey->Height)
  {
    textY += (softkey->Height - textHeight) / 2U;
  }

  error |= Lcd_Print(textX, textY, softkey->Text, text, fill, DISPLAY_FONT);

  return error ? DISPLAY_ERROR_LCD : 0;
}

// Returns true if the point (x, y) lies inside the softkey.
static bool Display_Contains(Display_Softkey_t const * softkey, int16_t x, int16_t y)
{
  return (x >= (int32_t)softkey->X) &&
         (x <  (int32_t)softkey->X + softkey->Width) &&
         (y >= (int32_t)softkey->Y) &&
         (y <  (int32_t)softkey->Y + softkey->Height);
}

// Sets the enabled state and redraws the softkey.
static int Display_SetEnabled(int id, bool enabled)
{
  if(!Display_IsValidId(id))
  {
    return DISPLAY_ERROR_INVALID_ID;
  }

  Display_Softkey_t * softkey = &Display_Softkeys[id];

  if(!softkey->Registered)
  {
    return DISPLAY_ERROR_NOT_REGISTERED;
  }

  // Only redraw if the state changes, to avoid flickering.
  if(softkey->Enabled == enabled)
  {
    return 0;
  }

  softkey->Enabled = enabled;
  return Display_DrawSoftkey(softkey);
}


/*******************************************************************************
  Public functions
*******************************************************************************/

int Display_SetSoftkey(
  int id,
  uint16_t x,
  uint16_t y,
  uint16_t width,
  uint16_t height,
  char const * text,
  SoftkeyCallback_t callback)
{
  if(!Display_IsValidId(id))
  {
    return DISPLAY_ERROR_INVALID_ID;
  }

  if((text == NULL) || (callback == NULL))
  {
    return DISPLAY_ERROR_INVALID_ARGUMENT;
  }

  // Store the softkey (replaces an existing softkey with the same id).
  Display_Softkey_t * softkey = &Display_Softkeys[id];
  softkey->X          = x;
  softkey->Y          = y;
  softkey->Width      = width;
  softkey->Height     = height;
  softkey->Text       = text;
  softkey->Callback   = callback;
  softkey->Registered = true;
  softkey->Enabled    = true;

  return Display_DrawSoftkey(softkey);
}

int Display_DisableSoftkey(int id)
{
  return Display_SetEnabled(id, false);
}

int Display_EnableSoftkey(int id)
{
  return Display_SetEnabled(id, true);
}

int Display_CheckSoftkeys(void)
{
  bool     touched = false;
  uint16_t tscX    = 0;
  uint16_t tscY    = 0;

  int error = Tsc_Read(&touched, &tscX, &tscY, DISPLAY_TSC_SAMPLES);

  // No touch (or touch released while sampling): not an error.
  if(!touched)
  {
    Display_WasTouched = false;
    return 0;
  }

  if(error)
  {
    return DISPLAY_ERROR_TSC;
  }

  // The callback is only called once per touch.
  if(Display_WasTouched)
  {
    return 0;
  }
  Display_WasTouched = true;

  // Convert to display coordinates (the TSC must have been calibrated).
  int16_t lcdX = 0;
  int16_t lcdY = 0;
  Tsc_ToLcd(tscX, tscY, &lcdX, &lcdY);

  for(int id = 0; id < DISPLAY_SOFTKEY_COUNT; id++)
  {
    Display_Softkey_t const * softkey = &Display_Softkeys[id];

    if(softkey->Registered && softkey->Enabled &&
       Display_Contains(softkey, lcdX, lcdY))
    {
      // The callback may change the softkeys, so stop after the first hit.
      softkey->Callback(id);
      break;
    }
  }

  return 0;
}

module.exports = [
  {
    "type": "heading",
    "defaultValue": "24 Hour Hand"
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Preview"
      },
      {
        "type": "text",
        "id": "watchface-preview-container",
        "defaultValue": "<div style=\"text-align:center;padding:8px 0;\"><canvas id=\"watchface-preview\" width=\"220\" height=\"220\" style=\"border-radius:50%;box-shadow:0 2px 8px rgba(0,0,0,0.25);display:block;margin:0 auto 10px auto;\"></canvas><div style=\"font-size:13px;opacity:0.85;margin-bottom:6px;\">Time: <span id=\"preview-time-label\">12:00</span><span id=\"preview-interval-label\"></span></div><div style=\"display:flex;align-items:center;justify-content:center;gap:8px;max-width:260px;margin:0 auto;\"><input id=\"preview-time-slider\" type=\"range\" min=\"0\" max=\"1439\" step=\"1\" value=\"720\" style=\"flex:1;\"><button id=\"preview-play-btn\" type=\"button\" style=\"padding:4px 10px;border-radius:4px;border:1px solid #888;background:transparent;color:inherit;font-size:12px;cursor:pointer;\">Play</button></div></div>"
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Dial Mode"
      },
      {
        "type": "select",
        "messageKey": "DialMode",
        "defaultValue": "0",
        "label": "Mode",
        "description": "Ora Italica places local sunset at the 3 o'clock position using phone location.",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Noon at Top",
            "value": "0"
          },
          {
            "label": "Midnight at Top",
            "value": "1"
          },
          {
            "label": "Ora Italica (Sunset at 3 o'clock)",
            "value": "2"
          }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "OraItalicaAvemaria",
        "label": "Avemaria (+30 min)",
        "description": "Start the day 30 minutes after sunset.",
        "defaultValue": false
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Dial Markers"
      },
      {
        "type": "select",
        "messageKey": "DialStyle",
        "defaultValue": "1",
        "label": "Marker Style",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Ticks",
            "value": "0"
          },
          {
            "label": "Roman Numerals (I–XXIV)",
            "value": "1"
          },
          {
            "label": "Arabic Numerals (0–23)",
            "value": "2"
          },
          {
            "label": "Cardinal Numerals (4 + Ticks)",
            "value": "3"
          }
        ]
      },
      {
        "type": "select",
        "messageKey": "CardinalStyle",
        "defaultValue": "0",
        "label": "Cardinal Style",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Arabic Numerals (0, 6, 12, 18)",
            "value": "0"
          },
          {
            "label": "Roman Numerals (VI, XII, XVIII, XXIV)",
            "value": "1"
          }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "RomanRadial",
        "label": "Center-Out Orientation",
        "description": "Write each numeral outward from the center instead of around the circle.",
        "defaultValue": true
      },
      {
        "type": "select",
        "messageKey": "NumeralFont",
        "defaultValue": "1",
        "label": "Typeface",
        "description": "Applies to Arabic numerals and Roman numeral stroke style.",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Sans-Serif",
            "value": "0"
          },
          {
            "label": "Serif",
            "value": "1"
          },
          {
            "label": "Monospace",
            "value": "2"
          }
        ]
      },
      {
        "type": "select",
        "messageKey": "NumeralSize",
        "defaultValue": "2",
        "label": "Size",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Small",
            "value": "0"
          },
          {
            "label": "Medium",
            "value": "1"
          },
          {
            "label": "Large",
            "value": "2"
          }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "NumeralBold",
        "label": "Bold",
        "defaultValue": true
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Date & Calendar"
      },
      {
        "type": "select",
        "messageKey": "DateLayout",
        "defaultValue": "2",
        "label": "Display",
        "description": "Show a classic date window, a 12-month and day-of-month ring, or both.",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Off",
            "value": "0"
          },
          {
            "label": "Date Window",
            "value": "1"
          },
          {
            "label": "Calendar Ring",
            "value": "2"
          },
          {
            "label": "Window + Calendar Ring",
            "value": "3"
          }
        ]
      },
      {
        "type": "select",
        "messageKey": "DateFormat",
        "defaultValue": "1",
        "label": "Date Format",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Day Only (20)",
            "value": "0"
          },
          {
            "label": "Month & Day (DEC 20)",
            "value": "1"
          },
          {
            "label": "Day & Month (20 DEC)",
            "value": "2"
          },
          {
            "label": "Numeric M/D (12/20)",
            "value": "3"
          },
          {
            "label": "Numeric D/M (20/12)",
            "value": "4"
          },
          {
            "label": "Roman Month + Day (XII 20)",
            "value": "5"
          },
          {
            "label": "All Roman (XII·XX)",
            "value": "6"
          }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "DateWeekday",
        "label": "Show Weekday",
        "description": "Include the 3-letter day of the week (e.g., SUN).",
        "defaultValue": false
      },
      {
        "type": "select",
        "messageKey": "DatePosition",
        "defaultValue": "0",
        "label": "Position",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Bottom (6 o'clock)",
            "value": "0"
          },
          {
            "label": "Top (12 o'clock)",
            "value": "1"
          },
          {
            "label": "Right (3 o'clock)",
            "value": "2"
          },
          {
            "label": "Left (9 o'clock)",
            "value": "3"
          }
        ]
      },
      {
        "type": "select",
        "messageKey": "DateStyle",
        "defaultValue": "1",
        "label": "Window Style",
        "description": "Boxed adds an accent border; Inverted swaps Text Color and Background.",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Plain",
            "value": "0"
          },
          {
            "label": "Boxed",
            "value": "1"
          },
          {
            "label": "Inverted",
            "value": "2"
          }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "DateAutoFlip",
        "label": "Auto-Flip to Avoid Hand",
        "description": "Move the date window to the opposite side when the hand passes over it.",
        "defaultValue": false
      },
      {
        "type": "select",
        "messageKey": "DateFont",
        "defaultValue": "1",
        "label": "Typeface",
        "description": "Independent from the dial numeral typeface.",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Sans-Serif",
            "value": "0"
          },
          {
            "label": "Serif",
            "value": "1"
          },
          {
            "label": "Monospace",
            "value": "2"
          }
        ]
      },
      {
        "type": "select",
        "messageKey": "DateSize",
        "defaultValue": "0",
        "label": "Size",
        "description": "Ring modes cap at Medium to keep labels clear.",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Small",
            "value": "0"
          },
          {
            "label": "Medium",
            "value": "1"
          },
          {
            "label": "Large",
            "value": "2"
          }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "DateBold",
        "label": "Bold",
        "defaultValue": false
      },
      {
        "type": "color",
        "messageKey": "DateColor",
        "defaultValue": "0x000000",
        "label": "Text Color"
      },
      {
        "type": "color",
        "messageKey": "DateAccentColor",
        "defaultValue": "0xFF5500",
        "label": "Accent Color",
        "description": "Colors the Boxed border, active month badge, and elapsed/current day dots."
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Hand"
      },
      {
        "type": "select",
        "messageKey": "HandShape",
        "defaultValue": "0",
        "label": "Shape",
        "serializeValueAs": "integer",
        "options": [
          {
            "label": "Straight",
            "value": "0"
          },
          {
            "label": "Tapered",
            "value": "1"
          },
          {
            "label": "Sword",
            "value": "2"
          },
          {
            "label": "Arrow",
            "value": "3"
          }
        ]
      },
      {
        "type": "slider",
        "messageKey": "HandWidth",
        "defaultValue": 3,
        "label": "Width (px)",
        "description": "Thickness of the hand (scales with display size).",
        "min": 1,
        "max": 12,
        "step": 1
      },
      {
        "type": "slider",
        "messageKey": "HandLength",
        "defaultValue": 75,
        "label": "Tip Length (%)",
        "description": "Tip reach as a percentage of dial radius.",
        "min": 40,
        "max": 90,
        "step": 5
      },
      {
        "type": "slider",
        "messageKey": "HandTailLength",
        "defaultValue": 15,
        "label": "Tail Length (%)",
        "description": "Counterweight tail as a percentage of dial radius (0 for none).",
        "min": 0,
        "max": 35,
        "step": 5
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Colors"
      },
      {
        "type": "color",
        "messageKey": "BackgroundColor",
        "defaultValue": "0xFFFFFF",
        "label": "Background"
      },
      {
        "type": "color",
        "messageKey": "TickColor",
        "defaultValue": "0x000000",
        "label": "Ticks & Numerals"
      },
      {
        "type": "color",
        "messageKey": "HandColor",
        "defaultValue": "0xFF5500",
        "label": "Hand"
      },
      {
        "type": "color",
        "messageKey": "CenterRingColor",
        "defaultValue": "0x000000",
        "label": "Center Ring"
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Updates"
      },
      {
        "type": "slider",
        "messageKey": "UpdateInterval",
        "defaultValue": 1,
        "label": "Update Interval (min)",
        "description": "How often the hand updates (1 = every min, 60 = every hour). Higher values save battery.",
        "min": 1,
        "max": 60,
        "step": 1
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save Settings"
  }
];

module.exports = function(minified) {
  var clayConfig = this;

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var canvas = document.getElementById('watchface-preview');
    var timeSlider = document.getElementById('preview-time-slider');
    var timeLabel = document.getElementById('preview-time-label');
    var intervalLabel = document.getElementById('preview-interval-label');
    var playBtn = document.getElementById('preview-play-btn');
    if (!canvas || !canvas.getContext) {
      return;
    }

    var ctx = canvas.getContext('2d');
    var watchedItems = [];
    function getItem(key) {
      var item = clayConfig.getItemByMessageKey(key);
      if (item) {
        watchedItems.push(item);
      }
      return item;
    }

    var dialModeItem = getItem('DialMode');
    var dialStyleItem = getItem('DialStyle');
    var cardinalStyleItem = getItem('CardinalStyle');
    var romanRadialItem = getItem('RomanRadial');
    var numeralFontItem = getItem('NumeralFont');
    var numeralSizeItem = getItem('NumeralSize');
    var numeralBoldItem = getItem('NumeralBold');
    var avemariaItem = getItem('OraItalicaAvemaria');
    var bgItem = getItem('BackgroundColor');
    var tickItem = getItem('TickColor');
    var handItem = getItem('HandColor');
    var ringItem = getItem('CenterRingColor');
    var shapeItem = getItem('HandShape');
    var widthItem = getItem('HandWidth');
    var lengthItem = getItem('HandLength');
    var tailItem = getItem('HandTailLength');
    var intervalItem = getItem('UpdateInterval');
    var dateLayoutItem = getItem('DateLayout');
    var dateFormatItem = getItem('DateFormat');
    var dateWeekdayItem = getItem('DateWeekday');
    var datePositionItem = getItem('DatePosition');
    var dateStyleItem = getItem('DateStyle');
    var dateAutoFlipItem = getItem('DateAutoFlip');
    var dateFontItem = getItem('DateFont');
    var dateSizeItem = getItem('DateSize');
    var dateBoldItem = getItem('DateBold');
    var dateColorItem = getItem('DateColor');
    var dateAccentItem = getItem('DateAccentColor');
    var playTimer = null;

    function intToCssColor(val) {
      var hex = (Number(val) & 0xffffff).toString(16);
      while (hex.length < 6) {
        hex = '0' + hex;
      }
      return '#' + hex;
    }

    function formatTime(minutes) {
      var h = Math.floor(minutes / 60);
      var m = minutes % 60;
      return (h < 10 ? '0' : '') + h + ':' + (m < 10 ? '0' : '') + m;
    }

    function computeSunsetMinutes(date, latDeg, lonDeg) {
      var year = date.getFullYear();
      var isLeap = (year % 4 === 0 && year % 100 !== 0) || (year % 400 === 0);
      var daysInYear = isLeap ? 366 : 365;
      var yday = Math.floor((Date.UTC(year, date.getMonth(), date.getDate()) - Date.UTC(year, 0, 0)) / 86400000);
      var utcOffsetMin = -date.getTimezoneOffset();
      var rad = Math.PI / 180;
      var zenithRad = 90.833 * rad;
      var latRad = latDeg * rad;

      function pass(hourUtc) {
        var gamma = (2 * Math.PI / daysInYear) * (yday - 1 + (hourUtc - 12) / 24);
        var eqtime = 229.18 * (0.000075
          + 0.001868 * Math.cos(gamma)
          - 0.032077 * Math.sin(gamma)
          - 0.014615 * Math.cos(2 * gamma)
          - 0.040849 * Math.sin(2 * gamma));
        var decl = 0.006918
          - 0.399912 * Math.cos(gamma)
          + 0.070257 * Math.sin(gamma)
          - 0.006758 * Math.cos(2 * gamma)
          + 0.000907 * Math.sin(2 * gamma)
          - 0.002697 * Math.cos(3 * gamma)
          + 0.00148 * Math.sin(3 * gamma);
        var denom = Math.cos(latRad) * Math.cos(decl);
        if (Math.abs(denom) < 1e-10) {
          return null;
        }
        var cosHa = (Math.cos(zenithRad) / denom) - Math.tan(latRad) * Math.tan(decl);
        if (cosHa < -1 || cosHa > 1) {
          return null;
        }
        var haDeg = Math.acos(cosHa) / rad;
        return 720 - 4 * (lonDeg - haDeg) - eqtime;
      }

      var first = pass(18 - utcOffsetMin / 60);
      if (first === null) {
        return null;
      }
      var second = pass(first / 60);
      if (second === null) {
        second = first;
      }
      var localMin = Math.round(second + utcOffsetMin);
      return ((localMin % 1440) + 1440) % 1440;
    }

    function getPreviewSunset(useAvemaria) {
      var userData = clayConfig.meta && clayConfig.meta.userData;
      var loc = userData && userData.location;
      var base = 1080;
      var estimated = true;
      if (loc && typeof loc.lat === 'number' && typeof loc.lon === 'number') {
        var computed = computeSunsetMinutes(new Date(), loc.lat, loc.lon);
        if (computed !== null) {
          base = computed;
          estimated = false;
        }
      }
      if (useAvemaria) {
        base = (base + 30) % 1440;
      }
      return { minutes: base, estimated: estimated };
    }

    function setItemsVisible(list, show) {
      for (var i = 0; i < list.length; i++) {
        if (list[i]) {
          if (show) {
            list[i].show();
          } else {
            list[i].hide();
          }
        }
      }
    }

    function updateAvemariaVisibility() {
      if (!avemariaItem || !dialModeItem) {
        return;
      }
      setItemsVisible([avemariaItem], parseInt(dialModeItem.get(), 10) === 2);
    }

    function updateStyleOptionVisibility() {
      var style = dialStyleItem ? parseInt(dialStyleItem.get(), 10) : 1;
      var cardStyle = cardinalStyleItem ? parseInt(cardinalStyleItem.get(), 10) : 0;
      setItemsVisible([cardinalStyleItem], style === 3);
      setItemsVisible([romanRadialItem], style === 1 || (style === 3 && cardStyle === 1));
      setItemsVisible([numeralFontItem, numeralSizeItem, numeralBoldItem], style !== 0);
    }

    function updateDateOptionVisibility() {
      var layout = dateLayoutItem ? parseInt(dateLayoutItem.get(), 10) : 2;
      setItemsVisible([dateFormatItem, dateWeekdayItem, datePositionItem, dateStyleItem, dateAutoFlipItem],
                      layout === 1 || layout === 3);
      setItemsVisible([dateFontItem, dateSizeItem, dateBoldItem, dateColorItem, dateAccentItem],
                      layout !== 0);
    }

    var ROMAN_NUMERALS = [
      'I', 'II', 'III', 'IV', 'V', 'VI', 'VII', 'VIII',
      'IX', 'X', 'XI', 'XII', 'XIII', 'XIV', 'XV', 'XVI',
      'XVII', 'XVIII', 'XIX', 'XX', 'XXI', 'XXII', 'XXIII', 'XXIV'
    ];
    var MON_INITS = ['J', 'F', 'M', 'A', 'M', 'J', 'J', 'A', 'S', 'O', 'N', 'D'];
    var MON_NAMES = ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'];
    var WDAY_NAMES = ['SUN', 'MON', 'TUE', 'WED', 'THU', 'FRI', 'SAT'];
    var ROMAN_MONS = ['I', 'II', 'III', 'IV', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI', 'XII'];
    var R_TENS = ['', 'X', 'XX', 'XXX'];
    var R_ONES = ['', 'I', 'II', 'III', 'IV', 'V', 'VI', 'VII', 'VIII', 'IX'];
    var DATE_PX_TABLE = [12, 14, 18];
    var POS_ANGLES = [Math.PI, 0, Math.PI / 2, (3 * Math.PI) / 2];

    function drawRoundedRectPath(x, y, w, h, r) {
      ctx.beginPath();
      ctx.moveTo(x + r, y);
      ctx.lineTo(x + w - r, y);
      ctx.quadraticCurveTo(x + w, y, x + w, y + r);
      ctx.lineTo(x + w, y + h - r);
      ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h);
      ctx.lineTo(x + r, y + h);
      ctx.quadraticCurveTo(x, y + h, x, y + h - r);
      ctx.lineTo(x, y + r);
      ctx.quadraticCurveTo(x, y, x + r, y);
      ctx.closePath();
    }

    function drawDateAndRing(cx, cy, bgColor, handAngle, scalePx) {
      var dateLayout = dateLayoutItem ? parseInt(dateLayoutItem.get(), 10) : 2;
      if (dateLayout === 0) {
        return;
      }

      var today = new Date();
      var curYear = today.getFullYear();
      var curMon = today.getMonth();
      var curDay = today.getDate();
      var curWday = today.getDay();
      var dateColor = dateColorItem ? intToCssColor(dateColorItem.get()) : '#000000';
      var dateAccent = dateAccentItem ? intToCssColor(dateAccentItem.get()) : '#ff5500';
      var dateFontIdx = dateFontItem ? parseInt(dateFontItem.get(), 10) : 1;
      var dateSizeIdx = dateSizeItem ? parseInt(dateSizeItem.get(), 10) : 0;
      var dateBold = dateBoldItem ? !!dateBoldItem.get() : false;
      var dateFamily = (dateFontIdx === 1) ? 'serif' : ((dateFontIdx === 2) ? 'monospace' : 'sans-serif');
      var dateWeight = dateBold ? 'bold' : 'normal';

      if (dateLayout === 2 || dateLayout === 3) {
        var hasWin = (dateLayout === 3);
        var rMonth = scalePx(hasWin ? 78 : 82, 34);
        var rDay = scalePx(hasWin ? 62 : 66, 26);
        var daysInMon = new Date(curYear, curMon + 1, 0).getDate();

        for (var d = 1; d <= daysInMon; d++) {
          var dAng = (2 * Math.PI * (d - 1)) / daysInMon;
          var dx = cx + Math.sin(dAng) * rDay;
          var dy = cy - Math.cos(dAng) * rDay;
          var isMajor = (d % 5 === 0 || (d === 1 && d <= curDay));
          ctx.fillStyle = (d <= curDay) ? dateAccent : dateColor;
          var dotR = (d === curDay) ? scalePx(3, 2) : scalePx(isMajor ? 2 : 1, 1);
          ctx.beginPath();
          ctx.arc(dx, dy, dotR, 0, 2 * Math.PI);
          ctx.fill();
        }

        var ringSizeIdx = hasWin ? 0 : Math.min(dateSizeIdx, 1);
        var ringPx = Math.round(scalePx(DATE_PX_TABLE[ringSizeIdx], 8));
        var badgeR = scalePx(ringSizeIdx >= 1 ? 9 : 8, 5);
        ctx.font = dateWeight + ' ' + ringPx + 'px ' + dateFamily;
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        for (var m = 0; m < 12; m++) {
          var mAng = (2 * Math.PI * m) / 12;
          var mx = cx + Math.sin(mAng) * rMonth;
          var my = cy - Math.cos(mAng) * rMonth;
          if (m === curMon) {
            ctx.fillStyle = dateAccent;
            ctx.beginPath();
            ctx.arc(mx, my, badgeR, 0, 2 * Math.PI);
            ctx.fill();
            ctx.fillStyle = bgColor;
            var metrics = ctx.measureText(MON_INITS[m]);
            var drawX = mx;
            var drawY = my;
            if (metrics && typeof metrics.actualBoundingBoxLeft === 'number' &&
                typeof metrics.actualBoundingBoxRight === 'number' &&
                typeof metrics.actualBoundingBoxAscent === 'number' &&
                typeof metrics.actualBoundingBoxDescent === 'number') {
              drawX += (metrics.actualBoundingBoxLeft - metrics.actualBoundingBoxRight) / 2;
              drawY += (metrics.actualBoundingBoxAscent - metrics.actualBoundingBoxDescent) / 2;
            }
            ctx.fillText(MON_INITS[m], drawX, drawY);
          } else {
            ctx.fillStyle = dateColor;
            ctx.fillText(MON_INITS[m], mx, my);
          }
        }
      }

      if (dateLayout === 1 || dateLayout === 3) {
        var hasRing = (dateLayout === 3);
        var pos = datePositionItem ? parseInt(datePositionItem.get(), 10) : 0;
        var autoFlip = !!(dateAutoFlipItem && dateAutoFlipItem.get());
        if (autoFlip) {
          var diffAng = Math.abs(handAngle - POS_ANGLES[pos]);
          if (diffAng > Math.PI) {
            diffAng = 2 * Math.PI - diffAng;
          }
          if (diffAng <= (35 * Math.PI) / 180) {
            pos = pos ^ 1;
          }
        }

        var dateFmt = dateFormatItem ? parseInt(dateFormatItem.get(), 10) : 1;
        var showWday = !!(dateWeekdayItem && dateWeekdayItem.get());
        var dateStyle = dateStyleItem ? parseInt(dateStyleItem.get(), 10) : 1;
        var dateStr;
        if (dateFmt === 0) {
          dateStr = String(curDay);
        } else if (dateFmt === 2) {
          dateStr = curDay + ' ' + MON_NAMES[curMon];
        } else if (dateFmt === 3) {
          dateStr = (curMon + 1) + '/' + curDay;
        } else if (dateFmt === 4) {
          dateStr = curDay + '/' + (curMon + 1);
        } else if (dateFmt === 5) {
          dateStr = ROMAN_MONS[curMon] + ' ' + curDay;
        } else if (dateFmt === 6) {
          dateStr = ROMAN_MONS[curMon] + '·' + R_TENS[Math.floor(curDay / 10)] + R_ONES[curDay % 10];
        } else {
          dateStr = MON_NAMES[curMon] + ' ' + curDay;
        }

        var lines = [];
        if (!showWday) {
          lines.push(dateStr);
        } else if (hasRing || pos === 2 || pos === 3 || dateFmt === 1 || dateFmt === 2 || dateFmt === 5 || dateFmt === 6) {
          lines.push(WDAY_NAMES[curWday]);
          lines.push(dateStr);
        } else {
          lines.push(WDAY_NAMES[curWday] + ' ' + dateStr);
        }

        var winSizeIdx = hasRing ? Math.min(dateSizeIdx, 1) : dateSizeIdx;
        var winPx = Math.round(scalePx(DATE_PX_TABLE[winSizeIdx], 8));
        ctx.font = dateWeight + ' ' + winPx + 'px ' + dateFamily;
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        var maxLineW = 0;
        for (var li = 0; li < lines.length; li++) {
          var lw = ctx.measureText(lines[li]).width;
          if (lw > maxLineW) {
            maxLineW = lw;
          }
        }
        var lineH = winPx * 1.15;
        var padX = scalePx(6, 3);
        var padY = scalePx(4, 2);
        var boxW = maxLineW + padX * 2;
        var boxH = lines.length * lineH + padY * 2;

        var rWin = hasRing ? scalePx(35, 18) : scalePx((pos === 2 || pos === 3) ? 62 : 56, 24);
        var wx = cx + (pos === 2 ? rWin : (pos === 3 ? -rWin : 0));
        var wy = cy + (pos === 0 ? rWin : (pos === 1 ? -rWin : 0));
        var bx = wx - boxW / 2;
        var by = wy - boxH / 2;
        var cr = Math.min(3, boxH / 4);

        if (dateStyle === 1 || dateStyle === 2) {
          drawRoundedRectPath(bx, by, boxW, boxH, cr);
          if (dateStyle === 1) {
            ctx.fillStyle = bgColor;
            ctx.fill();
            ctx.strokeStyle = dateAccent;
            ctx.lineWidth = 1;
            ctx.stroke();
            ctx.fillStyle = dateColor;
          } else {
            ctx.fillStyle = dateColor;
            ctx.fill();
            ctx.fillStyle = bgColor;
          }
        } else {
          ctx.fillStyle = dateColor;
        }

        var startY = wy - ((lines.length - 1) * lineH) / 2;
        for (var lj = 0; lj < lines.length; lj++) {
          ctx.fillText(lines[lj], wx, startY + lj * lineH);
        }
      }
    }

    function drawHand(cx, cy, radius, handAngle, handColor, handShape, handWidth, handLengthPct, handTailPct, scalePx) {
      var tipLen = Math.max(10, (radius * handLengthPct) / 100);
      var tailLen = (radius * handTailPct) / 100;
      var width = scalePx(handWidth, 1);

      ctx.save();
      ctx.translate(cx, cy);
      ctx.rotate(handAngle);

      if (handShape === 0) {
        ctx.strokeStyle = handColor;
        ctx.lineWidth = width;
        ctx.lineCap = 'round';
        ctx.beginPath();
        ctx.moveTo(0, tailLen > 0 ? tailLen : 0);
        ctx.lineTo(0, -tipLen);
        ctx.stroke();
      } else {
        ctx.fillStyle = handColor;
        ctx.beginPath();
        if (handShape === 1) {
          var halfW = Math.max(0.5, width / 2);
          ctx.moveTo(0, -tipLen);
          ctx.lineTo(halfW, 0);
          if (tailLen > 0) {
            ctx.lineTo(halfW, tailLen);
            ctx.lineTo(-halfW, tailLen);
          }
          ctx.lineTo(-halfW, 0);
        } else if (handShape === 2) {
          var bellyHw = Math.max(scalePx(2, 1), (width + scalePx(1, 0.5)) / 2);
          var waistHw = Math.max(1, bellyHw / 2);
          var shoulderY = Math.max(4, tipLen * 0.35);
          ctx.moveTo(0, -tipLen);
          ctx.lineTo(bellyHw, -shoulderY);
          ctx.lineTo(waistHw, 0);
          if (tailLen > 0) {
            ctx.lineTo(0, tailLen);
          }
          ctx.lineTo(-waistHw, 0);
          ctx.lineTo(-bellyHw, -shoulderY);
        } else {
          var shaftHw = Math.max(0.5, width / 2);
          var headHw = Math.max(shaftHw + scalePx(3, 2), width);
          var headLen = Math.min(tipLen / 2, Math.max(scalePx(8, 5), headHw * 2));
          var neckY = tipLen - headLen;
          ctx.moveTo(0, -tipLen);
          ctx.lineTo(headHw, -neckY);
          ctx.lineTo(shaftHw, -neckY);
          ctx.lineTo(shaftHw, tailLen);
          ctx.lineTo(-shaftHw, tailLen);
          ctx.lineTo(-shaftHw, -neckY);
          ctx.lineTo(-headHw, -neckY);
        }
        ctx.closePath();
        ctx.fill();
      }
      ctx.restore();
    }

    var REF_RADIUS = 130;

    function scaleForRadius(radius, refPx, minPx) {
      return Math.max(minPx, (refPx * radius) / REF_RADIUS);
    }

    function hourAtSlot(dialMode, slot) {
      if (dialMode === 1) {
        return slot % 24;
      }
      if (dialMode === 2) {
        return (slot + 18) % 24;
      }
      return (slot + 12) % 24;
    }

    function drawTicks(cx, cy, radius, tickColor, skipCardinal, scalePx) {
      var outerR = radius - scalePx(8, 2);
      var cardinalR = radius - scalePx(28, 10);
      var hourR = radius - scalePx(22, 8);
      var halfR = radius - scalePx(15, 5);
      var cardinalStroke = scalePx(3, 2);
      var hourStroke = scalePx(2, 1.5);
      var halfStroke = scalePx(1, 1);

      ctx.strokeStyle = tickColor;
      ctx.lineCap = 'round';
      for (var i = 0; i < 48; i++) {
        if (skipCardinal && (i % 12 === 0)) {
          continue;
        }
        var angle = (2 * Math.PI * i) / 48;
        var sinA = Math.sin(angle);
        var cosA = Math.cos(angle);
        var innerR;
        if (i % 12 === 0) {
          ctx.lineWidth = cardinalStroke;
          innerR = cardinalR;
        } else if (i % 2 === 0) {
          ctx.lineWidth = hourStroke;
          innerR = hourR;
        } else {
          ctx.lineWidth = halfStroke;
          innerR = halfR;
        }
        ctx.beginPath();
        ctx.moveTo(cx + sinA * innerR, cy - cosA * innerR);
        ctx.lineTo(cx + sinA * outerR, cy - cosA * outerR);
        ctx.stroke();
      }
    }

    function romanGlyphPt(cx, cy, rNum, isSpoke, slotAng, spokeSin, spokeCos, u, v) {
      if (isSpoke) {
        var ax = cx + Math.sin(slotAng) * rNum;
        var ay = cy - Math.cos(slotAng) * rNum;
        return [ax + u * spokeCos - v * spokeSin, ay + u * spokeSin + v * spokeCos];
      }
      var theta = slotAng + u / rNum;
      var r = rNum - v;
      return [cx + r * Math.sin(theta), cy - r * Math.cos(theta)];
    }

    function strokeRomanSeg(cx, cy, rNum, isSpoke, slotAng, spokeSin, spokeCos, u0, v0, u1, v1) {
      var p0 = romanGlyphPt(cx, cy, rNum, isSpoke, slotAng, spokeSin, spokeCos, u0, v0);
      var p1 = romanGlyphPt(cx, cy, rNum, isSpoke, slotAng, spokeSin, spokeCos, u1, v1);
      ctx.moveTo(p0[0], p0[1]);
      ctx.lineTo(p1[0], p1[1]);
    }

    function drawRomanNumerals(cx, cy, dialMode, tickColor, numFont, numSize, numBold, isSpoke, cardinalOnly, scalePx) {
      // Vector Roman numerals (I–XXIV), around the rim or center-out spokes
      var isSerif = (numFont === 1);
      var isMono = (numFont === 2);
      var slotStep = cardinalOnly ? 6 : 1;
      var rNum;
      var halfH;
      var wVx;
      var gap;
      if (numSize === 0) {
        halfH = scalePx(4, 2);
        wVx = scalePx(cardinalOnly ? 5 : 4, 2);
        gap = scalePx(2, 1);
      } else if (numSize === 2) {
        halfH = scalePx(cardinalOnly ? 6 : 5, 3);
        wVx = scalePx(cardinalOnly ? 7 : 6, 3);
        gap = scalePx(3, 2);
      } else {
        halfH = scalePx(cardinalOnly ? 5 : 4, 3);
        wVx = scalePx(cardinalOnly ? 6 : 5, 3);
        gap = scalePx(cardinalOnly || isSpoke ? 3 : 2, 1);
      }
      if (isSerif) {
        gap = Math.max(gap, scalePx(3, 2));
      }
      if (isMono) {
        wVx = Math.max(wVx - scalePx(1, 0), scalePx(3, 2));
      }
      if (numBold) {
        gap += scalePx(1, 0);
      }
      if (cardinalOnly) {
        rNum = scalePx(isSpoke ? ((numSize === 2) ? 109 : 113) : 115, 48);
      } else {
        rNum = scalePx(isSpoke ? 111 : 115, 48);
      }
      var serifHalf = isSerif ? Math.max(0.75, scalePx(1, 0.75)) : 0;
      var strokeW = Math.max(1, scalePx(numBold ? 1.8 : 1, 1));
      if (!cardinalOnly && !isSpoke) {
        var innerR = Math.max(rNum - halfH - strokeW / 2, 1);
        var slotArc = (2 * Math.PI * innerR) / 24;
        var maxW = Math.max(slotArc - scalePx(3, 2), 8);
        var serifPad = isSerif ? (serifHalf * 2) : 0;
        var minW = scalePx(3, 2);
        var minG = scalePx(2, 1.5);
        var step = scalePx(0.25, 0.25);
        while (Math.max(3 * wVx + 3 * gap, 2 * wVx + 4 * gap) + strokeW + serifPad > maxW &&
               (gap > minG || wVx > minW)) {
          if (gap > wVx - scalePx(1, 0.5) && gap > minG) {
            gap = Math.max(minG, gap - step);
          } else if (wVx > minW) {
            wVx = Math.max(minW, wVx - step);
          } else {
            gap = Math.max(minG, gap - step);
          }
        }
      }

      ctx.strokeStyle = tickColor;
      ctx.lineWidth = strokeW;
      ctx.lineCap = 'round';
      ctx.lineJoin = 'round';
      for (var s = 0; s < 24; s += slotStep) {
        var hr = hourAtSlot(dialMode, s);
        var text = ROMAN_NUMERALS[hr === 0 ? 23 : hr - 1];
        var totalW = 0;
        for (var c = 0; c < text.length; c++) {
          totalW += (text.charAt(c) === 'I') ? 0 : wVx;
          if (c + 1 < text.length) {
            totalW += gap;
          }
        }
        var ang = (2 * Math.PI * s) / 24;
        var spokeAng = ang - Math.PI / 2;
        var spokeSin = Math.sin(spokeAng);
        var spokeCos = Math.cos(spokeAng);
        var u = -totalW / 2;
        for (var k = 0; k < text.length; k++) {
          var ch = text.charAt(k);
          ctx.beginPath();
          if (ch === 'I') {
            strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u, -halfH, u, halfH);
            if (isSerif) {
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u - serifHalf, -halfH, u + serifHalf, -halfH);
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u - serifHalf, halfH, u + serifHalf, halfH);
            }
            u += gap;
          } else if (ch === 'V') {
            var pTl = romanGlyphPt(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u, -halfH);
            var pBm = romanGlyphPt(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u + wVx / 2, halfH);
            var pTr = romanGlyphPt(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u + wVx, -halfH);
            ctx.moveTo(pTl[0], pTl[1]);
            ctx.lineTo(pBm[0], pBm[1]);
            ctx.lineTo(pTr[0], pTr[1]);
            if (isSerif) {
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u - serifHalf, -halfH, u + serifHalf, -halfH);
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u + wVx - serifHalf, -halfH, u + wVx + serifHalf, -halfH);
            }
            u += wVx + gap;
          } else {
            strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u, -halfH, u + wVx, halfH);
            strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u + wVx, -halfH, u, halfH);
            if (isSerif) {
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u - serifHalf, -halfH, u + serifHalf, -halfH);
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u + wVx - serifHalf, -halfH, u + wVx + serifHalf, -halfH);
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u - serifHalf, halfH, u + serifHalf, halfH);
              strokeRomanSeg(cx, cy, rNum, isSpoke, ang, spokeSin, spokeCos, u + wVx - serifHalf, halfH, u + wVx + serifHalf, halfH);
            }
            u += wVx + gap;
          }
          ctx.stroke();
        }
      }
    }

    function renderPreview() {
      var size = canvas.width;
      var cx = size / 2;
      var cy = size / 2;
      var radius = size / 2;
      var scalePx = function(refPx, minPx) {
        return scaleForRadius(radius, refPx, minPx);
      };

      var dialMode = dialModeItem ? parseInt(dialModeItem.get(), 10) : 0;
      var bgColor = bgItem ? intToCssColor(bgItem.get()) : '#ffffff';
      var tickColor = tickItem ? intToCssColor(tickItem.get()) : '#000000';
      var handColor = handItem ? intToCssColor(handItem.get()) : '#ff5500';
      var ringColor = ringItem ? intToCssColor(ringItem.get()) : '#000000';
      var handShape = shapeItem ? parseInt(shapeItem.get(), 10) : 0;
      var handWidth = widthItem ? Number(widthItem.get()) : 3;
      var handLengthPct = lengthItem ? Number(lengthItem.get()) : 75;
      var handTailPct = tailItem ? Number(tailItem.get()) : 15;
      var updateInterval = intervalItem ? Math.max(1, Math.min(60, parseInt(intervalItem.get(), 10) || 1)) : 1;

      var minutes = timeSlider ? parseInt(timeSlider.value, 10) : 720;
      if (isNaN(minutes)) {
        minutes = 720;
      }
      var displayedMinutes = Math.floor(minutes / updateInterval) * updateInterval;
      var useAvemaria = !!(avemariaItem && avemariaItem.get());
      var sunsetInfo = dialMode === 2 ? getPreviewSunset(useAvemaria) : null;

      if (timeLabel) {
        timeLabel.textContent = formatTime(minutes);
      }
      if (intervalLabel) {
        var metaParts = [];
        if (updateInterval > 1) {
          metaParts.push('Shown: ' + formatTime(displayedMinutes) + ' (every ' + updateInterval + ' min)');
        }
        if (sunsetInfo) {
          metaParts.push((useAvemaria ? 'Avemaria: ' : 'Sunset: ') + formatTime(sunsetInfo.minutes) + (sunsetInfo.estimated ? ' (default)' : ''));
        }
        intervalLabel.textContent = metaParts.length ? ' · ' + metaParts.join(' · ') : '';
      }

      // Background
      ctx.clearRect(0, 0, size, size);
      ctx.fillStyle = bgColor;
      ctx.fillRect(0, 0, size, size);

      // Dial markers (Ticks, Roman I–XXIV, Arabic 0–23, Cardinal)
      var dialStyle = dialStyleItem ? parseInt(dialStyleItem.get(), 10) : 1;
      var numFont = numeralFontItem ? parseInt(numeralFontItem.get(), 10) : 1;
      var numSize = numeralSizeItem ? parseInt(numeralSizeItem.get(), 10) : 2;
      var numBold = numeralBoldItem ? !!numeralBoldItem.get() : true;
      var isSpoke = romanRadialItem ? !!romanRadialItem.get() : true;
      var cardStyle = cardinalStyleItem ? parseInt(cardinalStyleItem.get(), 10) : 0;
      var fontFamily = (numFont === 1) ? 'serif' : ((numFont === 2) ? 'monospace' : 'sans-serif');
      var fontWeight = numBold ? 'bold' : 'normal';

      if (dialStyle === 1) {
        drawRomanNumerals(cx, cy, dialMode, tickColor, numFont, numSize, numBold, isSpoke, false, scalePx);
      } else if (dialStyle === 2) {
        // All 24 Arabic numbers (0–23)
        var rArab = scalePx(110, 48);
        var arabPx = (numSize === 0) ? 12 : ((numSize === 2) ? 18 : 14);
        ctx.fillStyle = tickColor;
        ctx.font = fontWeight + ' ' + Math.round(scalePx(arabPx, 8)) + 'px ' + fontFamily;
        ctx.textAlign = 'center';
        ctx.textBaseline = 'middle';
        for (var a = 0; a < 24; a++) {
          var angA = (2 * Math.PI * a) / 24;
          ctx.fillText(String(hourAtSlot(dialMode, a)), cx + Math.sin(angA) * rArab, cy - Math.cos(angA) * rArab);
        }
      } else if (dialStyle === 3) {
        // Cardinal positions (0/6/12/18 or VI/XII/XVIII/XXIV) + remaining ticks
        drawTicks(cx, cy, radius, tickColor, true, scalePx);
        if (cardStyle === 1) {
          drawRomanNumerals(cx, cy, dialMode, tickColor, numFont, numSize, numBold, isSpoke, true, scalePx);
        } else {
          var rCard = scalePx((numSize === 2) ? 111 : 115, 48);
          var cardPx = (numSize === 0) ? 18 : ((numSize === 2) ? 30 : 24);
          ctx.fillStyle = tickColor;
          ctx.font = fontWeight + ' ' + Math.round(scalePx(cardPx, 12)) + 'px ' + fontFamily;
          ctx.textAlign = 'center';
          ctx.textBaseline = 'middle';
          for (var q = 0; q < 24; q += 6) {
            var angQ = (2 * Math.PI * q) / 24;
            ctx.fillText(String(hourAtSlot(dialMode, q)), cx + Math.sin(angQ) * rCard, cy - Math.cos(angQ) * rCard);
          }
        }
      } else {
        drawTicks(cx, cy, radius, tickColor, false, scalePx);
      }

      // Hand angle based on dial mode, quantized to UpdateInterval
      var shiftedMinutes;
      if (dialMode === 1) {
        // Midnight at Top
        shiftedMinutes = displayedMinutes % 1440;
      } else if (dialMode === 2) {
        // Ora Italica: sunset at Right / 3 o'clock (90 deg = 360 min)
        shiftedMinutes = (displayedMinutes - sunsetInfo.minutes + 360 + 1440) % 1440;
      } else {
        // Noon at Top
        shiftedMinutes = (displayedMinutes + 720) % 1440;
      }

      var handAngle = (2 * Math.PI * shiftedMinutes) / 1440;
      drawDateAndRing(cx, cy, bgColor, handAngle, scalePx);
      drawHand(cx, cy, radius, handAngle, handColor, handShape, handWidth, handLengthPct, handTailPct, scalePx);

      // Center ring
      var ringOuter = scalePx(6, 4);
      var ringInner = scalePx(2, 1);
      ctx.fillStyle = ringColor;
      ctx.beginPath();
      ctx.arc(cx, cy, ringOuter, 0, 2 * Math.PI);
      ctx.fill();

      ctx.fillStyle = bgColor;
      ctx.beginPath();
      ctx.arc(cx, cy, ringInner, 0, 2 * Math.PI);
      ctx.fill();
    }

    function stopPlay() {
      if (playTimer !== null) {
        clearInterval(playTimer);
        playTimer = null;
      }
      if (playBtn) {
        playBtn.textContent = 'Play';
      }
    }

    if (timeSlider) {
      var now = new Date();
      timeSlider.value = String(now.getHours() * 60 + now.getMinutes());
      timeSlider.addEventListener('input', function() {
        stopPlay();
        renderPreview();
      });
      timeSlider.addEventListener('change', renderPreview);
    }

    if (playBtn && timeSlider) {
      playBtn.addEventListener('click', function() {
        if (playTimer !== null) {
          stopPlay();
          return;
        }
        playBtn.textContent = 'Pause';
        playTimer = setInterval(function() {
          var next = (parseInt(timeSlider.value, 10) + 1) % 1440;
          timeSlider.value = String(next);
          renderPreview();
        }, 25);
      });
    }

    clayConfig.on(clayConfig.EVENTS.BEFORE_DESTROY, stopPlay);

    for (var i = 0; i < watchedItems.length; i++) {
      var item = watchedItems[i];
      item.on('change', renderPreview);
      if (item.$manipulatorTarget && item.$manipulatorTarget[0]) {
        item.$manipulatorTarget[0].addEventListener('input', renderPreview);
      }
    }

    if (dialModeItem) {
      dialModeItem.on('change', updateAvemariaVisibility);
    }
    if (dialStyleItem) {
      dialStyleItem.on('change', updateStyleOptionVisibility);
    }
    if (cardinalStyleItem) {
      cardinalStyleItem.on('change', updateStyleOptionVisibility);
    }
    if (dateLayoutItem) {
      dateLayoutItem.on('change', updateDateOptionVisibility);
    }
    updateAvemariaVisibility();
    updateStyleOptionVisibility();
    updateDateOptionVisibility();
    renderPreview();
  });
};

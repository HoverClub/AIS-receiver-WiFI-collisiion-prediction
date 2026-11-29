// Content is included in html.h map_html template
// 
// refs:
// https://github.com/nawre/arpaocalc/blob/master/arpaocalc.py
// https://github.com/varshavr92/SituationalAwareness 

// wait unti leverythign loaded!
window.onload = function() {
    
// Handle browser back button
  window.onpageshow = function(event) {
    if (event.persisted) {
      window.location.reload();
    }
  };

  // collision warning levels
  const PRIMARY_HIGH = 3;
  const HIGH = 2;
  const MEDIUM = 1;
  const NONE = 0;

  const GEO_EN = %GEO%;  // true if geolocation is enabled
  const MAP_SIZE = %MAPSIZE%;
  const MIN_CPA = %CPA%;
  const MAX_VESSELS = 100; // max # of vessels to keep track of

  let ctx = radar.getContext("2d");
  let mapData = {}; // json data from esp32
  let gpsCopy = {lat:undefined, lng:undefined, sog:undefined, cog:undefined};

  // canvas origin is top left, X+ to right, Y+ down.
  // Relative positions are converted to local east/north offsets in nMile,
  // then rendered with our vessel fixed at the map centre and course direction upward.
  ctx.translate(radar.width / 2, radar.height / 2); // origin to centre

  // vessels array
  let vessels = [];
  let audioContext = null;
  let highRiskActive = false;
  let highRiskTimer = null;


  class ReconnectingWebSocket {
    constructor(url) {
      this.url = url;
      this.ws = null;
      this.maxAttempts = 10;
      this.attempt = 0;
      this.connect();
    }

    connect() {
      this.ws = new WebSocket(this.url);

      this.ws.onopen = () => {
        console.log('WebSocket connected');
        this.attempt = 0; // Reset attempt counter on successful connection
      };

      this.ws.onmessage = (msg) => {
        console.log('Received:', msg.data);
        if (msg.data) {
          if (msg.data == "OK") return;
          try {
            mapData = JSON.parse(msg.data);
            // server sends JSON data, "terminal" for terminal, "rates" for rates div and "now" for an ais/gps update 
            if (mapData) { // Update from received map data if available
              if (Object.hasOwn(mapData, "now")) { // check if map AIS/GPS data
                if (Object.hasOwn(mapData, "our"))  // got GPS data?
                  gpsCopy = Object.assign({}, mapData.our); // update copy
                else
                  mapData.our = Object.assign({}, gpsCopy); // use our copy
                if (Object.hasOwn(mapData, "vessels"))
                  mapData.vessels.forEach((vessel) => { addVessel(vessel); });
                redrawMap(); //might only be our posn that changed
              }
              if (Object.hasOwn(mapData, "status")) 
                document.getElementById("status").innerHTML = mapData.status; // update status
            }

          } catch (err) {
            console.error("Failed to parse map data:", err);
          }
        }
      };

      this.ws.onclose = () => {
        console.warn('WebSocket closed. Reconnecting...');
        this.reconnect();
      };

      this.ws.onerror = (err) => {
        console.error('WebSocket error:', err);
        this.ws.close();
      };
    }

    reconnect() {
      if (this.attempt >= this.maxAttempts) {
        console.error('Max reconnection attempts reached.');
        return;
      }

      const delay = this.getBackoffDelay(this.attempt);
      console.log(`Reconnecting in ${delay}ms`);

      setTimeout(() => {
        this.attempt++;
        this.connect();
      }, delay);
    }

    getBackoffDelay(attempt) {
      const base = 500; // 0.5 second
      const max = 30000; // 30 seconds
      const jitter = Math.random() * 1000; // Add jitter
      return Math.min(base * 2 ** attempt + jitter, max);
    }

    send(data) {
      if (this.ws.readyState === WebSocket.OPEN) {
        this.ws.send(data);
      } else {
        console.warn('WebSocket not connected');
      }
    }
  }

  function unlockAudio() {
    const AudioContext = window.AudioContext || window.webkitAudioContext;
    if (!AudioContext) return;
    if (!audioContext) audioContext = new AudioContext();
    if (audioContext.state == "suspended") audioContext.resume();
  }

  function beepForHighRisk() {
    if (!audioContext || audioContext.state == "suspended") return false;

    const now = audioContext.currentTime;
    const oscillator = audioContext.createOscillator();
    const gain = audioContext.createGain();
    oscillator.type = "square";
    oscillator.frequency.setValueAtTime(880, now);
    oscillator.frequency.setValueAtTime(660, now + 0.12);
    gain.gain.setValueAtTime(0.18, now);
    gain.gain.exponentialRampToValueAtTime(0.001, now + 0.54);
    oscillator.connect(gain).connect(audioContext.destination);
    oscillator.start(now);
    oscillator.stop(now + 0.54);
    return true;
  }

  function startHighRiskAlert() {
    if (highRiskActive) return true;
    if (!audioContext || audioContext.state == "suspended") return false;

    highRiskActive = true;
    beepForHighRisk();
    highRiskTimer = setInterval(() => {
      if (!audioContext || audioContext.state == "suspended") return;
      beepForHighRisk();
    }, 1000);
    return true;
  }

  function stopHighRiskAlert() {
    if (highRiskTimer) {
      clearInterval(highRiskTimer);
      highRiskTimer = null;
    }
    highRiskActive = false;
  }

function showErr(err) {
  document.getElementById("geoStatus").innerHTML = err.code == 0 ? "" : "Geolocation error:" + err.code +  ' - ' + (err.message || "Unknown error");
}

function toDegMin(deg) { // to NMEA format ddmm.mmm
  const absolute = Math.abs(deg);
  const degrees = Math.trunc(absolute);
  const minutes = Number(((absolute - degrees) * 60).toFixed(4)); // 4 decimal places
  const nmea = (degrees * 100) + minutes; // ddmm.mmm
  return deg < 0 ? -nmea : nmea;
}

let positionRequestPending = false;

function scheduleNextPosition() {
  positionRequestPending = false;
  setTimeout(getPosition, 4000);
}

function getPosition() {
  if (positionRequestPending) return;
  positionRequestPending = true;

  if (navigator.geolocation) {
    navigator.geolocation.getCurrentPosition(
      position => {
        try {
          updatePosition(position);
        } finally {
          scheduleNextPosition();
        }
      },
      err => {
        try {
          showErr(err);
        } finally {
          scheduleNextPosition();
        }
      },
      {enableHighAccuracy: true, maximumAge: 5000, timeout: 5000}
    );
  } else {
    showErr({code: 100, message: " not supported by browser."});
//    scheduleNextPosition(); // no reschedule if not enabled/supported
  }
}
if (GEO_EN)
  getPosition();

function updatePosition(position) {

document.getElementById("geoVal").innerHTML = "Lat: " + position.coords.latitude.toFixed(4) + "°, Lng: " + position.coords.longitude.toFixed(4) + "°, SOG: " + (position.coords.speed ? (position.coords.speed * 1.94384).toFixed(1) : "0") + " kn, COG: " + (position.coords.heading !== null ? position.coords.heading.toFixed(1) : "N/A") + "° accuracy: " + position.coords.accuracy.toFixed(1) + "m";

// only update course if moving and accuracy is good (20m radius)
  if (position.coords.accuracy < 20) {
    // Update our vessel's position with geolocation data
    gpsCopy.lat = position.coords.latitude;
    gpsCopy.lng = position.coords.longitude;
    gpsCopy.sog = position.coords.speed ? position.coords.speed * 1.94384 : 0; // Convert m/s to knots
    gpsCopy.cog = position.coords.heading;
    mapData.now = Date.now();
    mapData.our = Object.assign({}, gpsCopy); // use our copy    
    redrawMap();
    showErr({code:0, message:""});

    const date = new Date();
    var coords = Object.assign({}, position.coords);
    coords.time = String(date.getHours()).padStart(2, '0') + String(date.getMinutes()).padStart(2, '0') + String(date.getSeconds()).padStart(2, '0') + "." + String(date.getMilliseconds()).padStart(3, '0');
    coords.date = String(date.getDate()).padStart(2, '0') + String(date.getMonth() + 1).padStart(2, '0') + String(date.getFullYear()).substring(2); 
    coords.latitude = toDegMin(position.coords.latitude);
    coords.longitude = toDegMin(position.coords.longitude);
    // send geo coords to server
//console.log(">>> socket.send()" + coords.time);
    socket.send(JSON.stringify(coords));
  } else
    showErr({code: 100, message: "not accurate enough for course update."});
}

  // add/update vessel data to vessels[] if the vessel is within 1.5x mapSize of our position
  function addVessel(vessel) {
    if (!Object.hasOwn(vessel, 'mmsi')) return false;

    const jvessel = Object.assign({}, vessel); // make copy to modify
    jvessel.time = mapData.now;
    jvessel.autoUpdateCount = 0;

    // For vessels that haven't been updated for more than maxTime (based on SOG and 
    // reporting intervals), calculate their theoretical position based on the current posn, 
    // SOG & COG. If more than 10 auto-updates occur in sequence then the vessel is deleted. 
    // Remove any vessels that are outside current map range (only if they have lat/lng).  Type5 
    // vessels without lat/lng will remain until the vessel array fills when they will be deleted.  This
    // avoids deleting vessels that have not yet reported their position.
    for (var i = 0; i < vessels.length; i++) {
      const maxTime = vessels[i].sog <=3 ? 190 : (vessels[i].sog < 14 ? 11 : (vessels[i].sog < 23 ? 7 : 3)); // secs + 1 AIS max.reporting delay ( based on speed).
      // valid vessel, NOT currently updating, update period has expired and has valid lat/lng values
      if (vessels[i].mmsi 
          && Object.hasOwn(jvessel, 'mmsi') && vessels[i].mmsi != jvessel.mmsi
          && Object.hasOwn(vessels[i], 'lat') && Object.hasOwn(vessels[i], 'lng')
          && Object.hasOwn(vessels[i], 'sog') && Object.hasOwn(vessels[i], 'cog')
          && Object.hasOwn(vessels[i], 'time') && (vessels[i].time + (maxTime * 1000)) < mapData.now) {

        // delete vessels with more than 10 autoupdates OR outwith map area
        if (vessels[i].autoUpdateCount >= 10 || !vessels[i].onMap)
          vessels[i].mmsi = 0;
        else {
          // calc new positon from delta expired time * SOG
          // could move vessel to outside map area - it'll be removed next addVessel
          const distance = vessels[i].sog * ((mapData.now - vessels[i].time) / 1000 / 3600) ; // distance travelled since last update
          vessels[i].lat += (distance * Math.cos(toRad(vessels[i].cog))) / 60; // nm to deg
          vessels[i].lng += (distance * Math.sin(toRad(vessels[i].cog))) / (60 * Math.cos(toRad(vessels[i].lat)));
          vessels[i].time = mapData.now; // update time
          vessels[i].autoUpdateCount++;
        }
      }
    }

    // update an existing entry?
    for (var i = 0; i < vessels.length; i++) {
      if (vessels[i].mmsi == jvessel.mmsi) {
        // AIS type1-3 position reports omit static type 5 fields such as name and callsign.
        vessels[i] = Object.assign({}, vessels[i], jvessel);
        return true;
      }
    }

    // find old unused entry to use
    for (var i = 0; i < vessels.length; i++) {
      if (vessels[i].mmsi == 0) {
        vessels[i] = {};                          // remove any leftover old properties
        vessels[i] = Object.assign({}, jvessel); // shallow copy works as all values are primitives
        return true;
      }
    }

    // if too many vessels in list then delete one that has no lat/lng values
    // OR has the largest TCPA (safest option as it is the lowest collision risk)
    if (vessels.length >= MAX_VESSELS) {
      let largestTCPA = 0;
      let largestTCPAidx = -1;
      for (var i = 0; i < vessels.length; i++) {
        if (vessels[i].mmsi) {
          if (!Object.hasOwn(vessels[i], "lat") && !Object.hasOwn(vessels[i], "lng")) {
            largestTCPAidx = i;
            break;
          }
          if (vessels[i].tcpa && (vessels[i].tcpa > largestTCPA)) {
            largestTCPA = vessels[i].tcpa;
            largestTCPAidx = i;
          }
        }
      }

      if (largestTCPAidx == -1) return false; // no valid vessels to delete
      vessels[largestTCPAidx] = {};                          // remove old properties
      vessels[largestTCPAidx] = Object.assign({}, jvessel); // overwrite with new vessel data
    } else {
      vessels.push(jvessel);  // add a new entry to array
    }
    return true;
  }

  function toRad(deg) {
    return deg * (Math.PI / 180);
  }

  // scale nMile (+/-) to pixel - 0,0 is map centre
  function nmToPixel(nmile) {
      return nmile * ((radar.height / 2) / MAP_SIZE);
  }

  function vesselHitRadius(vessel) {
    const length = nmToPixel(((Number(vessel.bow) || 0) + (Number(vessel.stern) || 0)) / 1852);
    return Math.max(20, length);
  }

  function collisionStatus(vessel) {
    if (vessel.warning == PRIMARY_HIGH)
      return "HIGH - first vessel we collide with";
    if (vessel.warning == HIGH)
      return "HIGH";
    if (vessel.warning == MEDIUM)
      return "MEDIUM - will pass within 1.5x min CPA";
    return "None";
  }

  function formatVesselField(key, value) {
    const labels = {
      nme: "Name",
      call: "Callsign",
      type: "Type",
      lat: "Latitude",
      lng: "Longitude",
      cog: "Course",
      trn: "Turning",
      sog: "Speed",
      nav: "Status",
      cpa: "Closest appr.",
      tcpa: "Time to CPA",
      dft: "Draught",
      dst: "Dest."
    };
    const units = {
      lat: "°",
      lng: "°",
      cog: "°",
      sog: " kn",
      cpa: " nm",
      tcpa: " min",
      dft: " m"
    };
    const displayValue = typeof value == "number" && Number.isFinite(value) ? value.toFixed(2) : String(value);
    return [labels[key] || key, displayValue + (units[key] || "")];
  }

  function showVesselPopup(vessel, isOurVessel = false) {
    const popup = document.getElementById("vesselPopup");
    const title = document.getElementById("vesselPopupTitle");
    const data = document.getElementById("vesselPopupData");
    title.textContent = isOurVessel ? "Our vessel (GPS)" : "MMSI " + vessel.mmsi;
    data.replaceChildren();

    const rows = isOurVessel ? [
      ["Latitude", Number(vessel.lat).toFixed(4) + "°"],
      ["Longitude", Number(vessel.lng).toFixed(4) + "°"],
      ["Course", Number(vessel.cog).toFixed(1) + "°"],
      ["Speed", Number(vessel.sog).toFixed(1) + " kn"]
    ] : [["Collision risk", collisionStatus(vessel)]];
    const excludes = ["time", "mmsi", "warning", "onMap", "autoUpdateCount", "meetingDistancePx", "canvasX", "canvasY", "canvasHitRadius", "bow", "stern", "stbd", "port"]; 
    for (const [key, value] of Object.entries(vessel)) {
      if (isOurVessel || excludes.includes(key)) continue;
      rows.push(formatVesselField(key, value));
    }
    if (Object.hasOwn(vessel, "bow") && Object.hasOwn(vessel, "stern") && Object.hasOwn(vessel, "stbd") && Object.hasOwn(vessel, "port")) {
      rows.push(["Length", String(vessel.bow + vessel.stern) + " m"], ["Width", String(vessel.stbd + vessel.port) + " m"]);
    }
    for (const [label, value] of rows) {
      const row = document.createElement("div");
      row.className = "vessel-popup-row";
      const labelElement = document.createElement("div");
      labelElement.className = "vessel-popup-label";
      labelElement.textContent = label;
      const valueElement = document.createElement("div");
      valueElement.textContent = value;
      row.append(labelElement, valueElement);
      data.append(row);
    }
    popup.hidden = false;
  }

  function hideVesselPopup() {
    document.getElementById("vesselPopup").hidden = true;
  }

  function drawArrow(size, fill) {
    ctx.beginPath();
    ctx.moveTo(0, -size * 0.5);
    ctx.lineTo(size * 0.45, -size * 0.05);
    ctx.lineTo(size * 0.18, -size * 0.05);
    ctx.lineTo(size * 0.18, size * 0.5);
    ctx.lineTo(-size * 0.18, size * 0.5);
    ctx.lineTo(-size * 0.18, -size * 0.05);
    ctx.lineTo(-size * 0.45, -size * 0.05);
    ctx.closePath();
    if (fill) ctx.fill();
    else ctx.stroke();
  }

  // Draw vessel icon at given position with heading (relative to our vessel at centre of map)
  // lat, lng are coords relative to our vessel in nm!
  function drawVessel(vessel, isOurVessel, isOurVesselWarning) {
    // Own vessel stays at the centre and points up. Other vessels are positioned
    // relative to our vessel and drawn with their own heading relative to us.
    ctx.save();
    if (!isOurVessel) {
      ctx.moveTo(0,0);
      ctx.rotate(toRad(-mapData.our.cog)); // rotate around centre to our vessel heading 
      ctx.translate(vessel.canvasX, vessel.canvasY); // shift origin to vessel centre locn
      ctx.rotate(toRad(vessel.cog)); // rotate to vessel heading
    }

    var color;
    var lineLength;
    var size;
    const isEstimated = !isOurVessel && vessel.autoUpdateCount > 0;
    const MIN_CPApx = nmToPixel(MIN_CPA);

    if (isOurVessel) {
      // Draw the CPA exclusion zone along our course, capped behind the vessel.
      lineLength = nmToPixel(MAP_SIZE);
      ctx.beginPath();
      ctx.moveTo(-MIN_CPApx, -lineLength);
      ctx.lineTo(MIN_CPApx, -lineLength);
      ctx.lineTo(MIN_CPApx, 0);
      ctx.arc(0, 0, MIN_CPApx, 0, Math.PI);
      ctx.closePath();
      ctx.fillStyle = isOurVesselWarning >= HIGH ? "rgba(255, 0, 0, 0.18)" : "rgba(0, 100, 255, 0.18)";
      ctx.fill();
      ctx.strokeStyle = isOurVesselWarning >= HIGH ? "rgba(255, 0, 0, 0.5)" : "rgba(0, 100, 255, 0.5)";
      ctx.lineWidth = 1;
      ctx.stroke();

      // Our vessel: filled arrow pointing forward/up canvas
      size = 30;
      ctx.fillStyle = "blue";
      drawArrow(size, true);
    } else {
      // Scale every vessel as an arrow based on its AIS length.
      const vesselLengthMeters = (Number(vessel.bow) || 0) + (Number(vessel.stern) || 0);
      size = vesselLengthMeters < 20 ? 20 : vesselLengthMeters > 200 ? MIN_CPApx : 20 + ((vesselLengthMeters - 20) / (200 - 20)) * (MIN_CPApx - 20);
      color = isEstimated && vessel.warning == NONE ? "#006400" : vessel.warning == NONE ? "green" : vessel.warning == MEDIUM ? "#b2d65e" : vessel.warning == PRIMARY_HIGH ? "red" : "orange";
      ctx.fillStyle = color;
      ctx.strokeStyle = color;
      ctx.lineWidth = 2;
      drawArrow(size, !isEstimated);
    }

    // Draw the forward course line for high-risk vessels.
    if (!isOurVessel && vessel.warning > MEDIUM) {
      lineLength = vessel.meetingDistancePx;
      ctx.strokeStyle = color;
      ctx.lineWidth = 2;
      ctx.setLineDash(isEstimated ? [] : [5, 5]);
      ctx.beginPath();
      ctx.moveTo(0, -size * 0.5); // point of arrow
      ctx.lineTo(0, -lineLength);
      ctx.stroke();
      if (!isOurVessel && Number.isFinite(vessel.meetingDistancePx)) {
        const markerY = -vessel.meetingDistancePx;
        ctx.strokeStyle = "white";
        ctx.lineWidth = 3;
        ctx.setLineDash([]);
        ctx.beginPath();
        ctx.moveTo(-6, markerY - 6);
        ctx.lineTo(6, markerY + 6);
        ctx.moveTo(6, markerY - 6);
        ctx.lineTo(-6, markerY + 6);
        ctx.stroke();
        ctx.strokeStyle = color;
        ctx.setLineDash(isEstimated ? [] : [5, 5]);
      }
      ctx.beginPath();
      ctx.moveTo(0, 0);            // arrow centre
      ctx.lineTo(0, MIN_CPApx);
      ctx.stroke();
      ctx.setLineDash([]);

      // Draw label with CPA/TCPA
      if (!isOurVessel && vessel.warning != NONE) {
        ctx.rotate(toRad(-vessel.cog));
        ctx.rotate(toRad(mapData.our.cog)); // undo rotates so text is horizontal
        ctx.fillStyle = vessel.warning >= HIGH ? "#f44" : "orange";
        ctx.font = "bold 11px Arial";
        ctx.textAlign = "left";
        ctx.textBaseline = "top";
        let label = (vessel.call ? "Callsign:" + vessel.call + "\n" : "") + "CPA: " + vessel.cpa.toFixed(2) + "nm\nTCPA: " + vessel.tcpa.toFixed(1) + "min";
        const lines = label.split("\n");
        for (let i = 0; i < lines.length; i++) {
          ctx.fillText(lines[i], 12, 10 + (i * 12));
        }
      }
    }
    ctx.restore(); // back to our rotation & origin
  }

  // Draw distance grid on map
  function drawGrid() {
    ctx.strokeStyle = "#333";
    ctx.lineWidth = 1;

    // Draw circles for distance (1nm, 2nm, etc.)
    for (let nm = 1; nm <= MAP_SIZE; nm++) {
      const radius = nmToPixel(nm); // nautical miles to pixels
      ctx.beginPath();
      ctx.arc(0, 0, radius, 0, 2 * Math.PI);
      ctx.stroke();
    }
  }

  // Redraw the entire map
  function redrawMap() {

    // Clear canvas
    ctx.fillStyle = "#000";
    let radius = nmToPixel(MAP_SIZE);
    ctx.fillRect(-radius, -radius, radius * 2, radius * 2);

    // Draw background grid
    drawGrid();

    // bail if no valid data for our vesel
    if (!mapData 
        || mapData.our.lat == undefined 
        || mapData.our.lng == undefined
        || mapData.our.cog == undefined
        || mapData.our.sog == undefined
      ) return;

    const radians = degrees => degrees * Math.PI / 180;
    let isOurVesselWarning = NONE;
    let shortestHighTcpa = Infinity;

    // Calculate CPA/TCPA and collision risk for each vessel.
    for (let vessel of vessels) {
      if (vessel.mmsi && Object.hasOwn(vessel, 'lat') && Object.hasOwn(vessel, 'lng') &&  Object.hasOwn(vessel, 'sog') && Object.hasOwn(vessel, 'cog')) {
        const deltaLat = vessel.lat - mapData.our.lat;
        const deltaLng = ((vessel.lng - mapData.our.lng + 540) % 360) - 180;
        const meanLat = radians((mapData.our.lat + vessel.lat) / 2);
        const east = deltaLng * Math.cos(meanLat) * 60;
        const north = deltaLat * 60;
        vessel.canvasX = nmToPixel(east); // left/right
        vessel.canvasY = -nmToPixel(north); // up/down (inverted as canvas is + down!)
        vessel.onMap = Math.hypot(east, north) < MAP_SIZE;

        const ourCourse = radians(mapData.our.cog);
        const vesselCourse = radians(vessel.cog);
        const ownEast = mapData.our.sog * Math.sin(ourCourse);
        const ownNorth = mapData.our.sog * Math.cos(ourCourse);
        const vesselEast = vessel.sog * Math.sin(vesselCourse);
        const vesselNorth = vessel.sog * Math.cos(vesselCourse);
        const relEast = vesselEast - ownEast;
        const relNorth = vesselNorth - ownNorth;
        const relSpeedSq = relEast * relEast + relNorth * relNorth;
        const tcpaHours = relSpeedSq > 0
          ? -(east * relEast + north * relNorth) / relSpeedSq
          : 0;
        vessel.tcpa = tcpaHours * 60;
        const cpaEast = east + relEast * tcpaHours;
        const cpaNorth = north + relNorth * tcpaHours;
        vessel.cpa = Math.hypot(cpaEast, cpaNorth);

        if (tcpaHours > 0) {
          if (vessel.cpa > MIN_CPA * 1.5 || vessel.cpa < 0) vessel.warning = NONE;
          else if (vessel.cpa > MIN_CPA) vessel.warning = MEDIUM;
          else {
            vessel.warning = HIGH;
            vessel.meetingDistancePx =  nmToPixel(vessel.sog * Math.abs(tcpaHours));
            if (vessel.tcpa < shortestHighTcpa)
              shortestHighTcpa = vessel.tcpa;
          }
        } else 
          vessel.warning = NONE; // moved away from us!
      } else
        vessel.onMap = false; // no lat/lng so not displayed
    }

    // Draw other vessels and set hit-test positions.
    for (let vessel of vessels) {
      if (!vessel["mmsi"]) continue;
      if (vessel.warning == HIGH) {
        if (vessel.tcpa == shortestHighTcpa)
          vessel.warning = PRIMARY_HIGH;
        isOurVesselWarning = HIGH; // flag for our vessel icon color
      }
      vessel.canvasHitRadius = vesselHitRadius(vessel);
      drawVessel(vessel, false, 0); // draw normal vessels
    }

    if (isOurVesselWarning >= HIGH)
      startHighRiskAlert();
    else
      stopHighRiskAlert();

    // draw our vessel AFTER checking other vessels cpa/etc..
    drawVessel({}, true, isOurVesselWarning);
  }

  radar.addEventListener("click", function(event) {
    if (!mapData.our) return;
    const rect = radar.getBoundingClientRect();
    const scaleX = radar.width / rect.width;
    const scaleY = radar.height / rect.height;
    const x = (event.clientX - rect.left) * scaleX - radar.width / 2;
    const y = (event.clientY - rect.top) * scaleY - radar.height / 2;
    const course = toRad(Number(mapData.our.cog) || 0);
    const hitX = x * Math.cos(course) - y * Math.sin(course);
    const hitY = x * Math.sin(course) + y * Math.cos(course);
    if (mapData.our && Math.hypot(x, y) <= 30) {
      showVesselPopup(mapData.our, true);
      return;
    }
    let selectedVessel = null;
    let nearestDistance = Infinity;
    for (const vessel of vessels) {
      if (!vessel.mmsi || vessel.canvasX === undefined) continue;
      const distance = Math.hypot(hitX - vessel.canvasX, hitY - vessel.canvasY);
      if (distance <= vessel.canvasHitRadius && distance < nearestDistance) {
        selectedVessel = vessel;
        nearestDistance = distance;
      }
    }
    if (selectedVessel) showVesselPopup(selectedVessel);
    else hideVesselPopup();
  });

  document.addEventListener("pointerdown", unlockAudio);
  document.addEventListener("keydown", unlockAudio);
  document.getElementById("vesselPopupClose").addEventListener("click", hideVesselPopup);

  // websocket for map
  const socket = new ReconnectingWebSocket("ws://" + window.location.hostname + "/ws");
};

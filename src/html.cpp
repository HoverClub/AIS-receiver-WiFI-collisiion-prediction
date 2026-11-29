// HTML text for NMEA AIS receiver

// disable access via users network - only direct AP access is permitted
const char no_access_html[] = R"rawliteral(
To access this page you need to connect to the the WiFi network "%aSSID%" then go to the web page http://%aIP%.<br>
)rawliteral";

const char index_html[] = R"rawliteral(
<!DOCTYPE HTML>
<html xmlns="http://www.w3.org/1999/xhtml" lang="en">
	<head>
		<meta charset="utf-8"/>
		<meta name="viewport" content="width=device-width, initial-scale=1">
		<link rel="icon" href="data:,">
    <link rel="stylesheet" type="text/css" href="style.css">
		<title>AIS Receiver Configuration</title>
	</head>
	<body>
		<div class="container">
			<div class="header">
				<h1>🛰️ AIS Receiver</h1>
				<div class="version">Configuration Panel • v%VERSION% © John Robertson 2026</div>
			</div>
			
			<div class="content">
				<form method="post" action="/">
					<!-- Error Display -->
					<div class="error-message" style="display:%ERR%">⚠️ %ERRSTR%</div>
					
					<!-- NMEA Settings Section -->
					<div class="form-section">
						<h2 class="section-title">📡 NMEA Configuration</h2>
						<p class="section-description">Configure how NMEA data is broadcast over UDP/TCP and serial interfaces.</p>
						
						<div class="form-group">
							<label for="NMEA_PORT">TCP/UDP Port</label>
							<input type="text" id="NMEA_PORT" name="NMEA_PORT" value="%NMEA_PORT%" maxlength="5" placeholder="10110">
						</div>
						<div class="info-box">
							The normal UDP port for NMEA AIS data is 10110, but can be changed to any valid port number (1-65535).
						</div>
						
						<div class="form-group">
							<label for="NMEA_BAUD">USB/Serial NMEA output Baud Rate</label>
							<select id="NMEA_BAUD" name="NMEA_BAUD">
								<option value="48" %B48%>4,800 bps</option>
								<option value="96" %B96%>9,600 bps</option>
								<option value="384" %B384%>38,400 bps</option>
								<option value="576" %B576%>57,600 bps</option>
								<option value="1152" %B1152%>115,200 bps</option>
							</select>
						</div>
						<div class="info-box">
							AIS senders transmit at 9600 bps, but a lower rate could be used if not all AIS slots are in use.
						</div>

						<div class="form-group">
							<label for="NMEAIN_BAUD">Serial port 1 NMEA input device Baud Rate</label>
							<select id="NMEAIN_BAUD" name="NMEAIN_BAUD">
								<option value="48" %IB48%>4,800 bps</option>
								<option value="96" %IB96%>9,600 bps</option>
								<option value="384" %IB384%>38,400 bps</option>
								<option value="576" %IB576%>57,600 bps</option>
								<option value="1152" %IB1152%>115,200 bps</option>
							</select>
						</div>
						<div class="info-box">
							Make sure the NMEA input device baud rate is not higher than the NMEA USB/Serial baud rate!
						</div>

 						<div class="form-group">
							<label for="GPS">GPS data source</label>
							<select id="GPS" name="GPS">
								<option value="0" %GP0%>GPS disabled</option>
								<option value="1" %GP1%>Onboard or external NMEA GPS hardware connected to Serial1</option>
								<option value="2" %GP2%>From browser device</option>
							</select>
						</div>
						<div class="info-box">
							Enables GPS data collection and broadcast (the collision avoidance web page requres GPS data).  Data can be collected 
              either from a GPS module connected to Serial1 OR from a browser (if the browser host device has a GPS module).<br>
						</div>

          </div>
					
					<div class="divider"></div>
					
					<!-- Local WiFi Network Section -->
					<div class="form-section">
						<h2 class="section-title">🌐 Local WiFi Network</h2>
						<p class="section-description">Connect this device to your existing local vessel, home or office WiFi network.</p>
						
						<div class="info-box">
							Leave the Network SSID empty to disable connection to a local network and use only the built-in access point (see below).
						</div>
						
						<div class="form-group">
							<label for="nSSID">Network SSID</label>
							<input type="text" id="nSSID" name="nSSID" value="%nSSID%" maxlength="32" placeholder="Your WiFi network name">
						</div>
						
						<div class="form-group">
							<label for="nPASSW">Network Password</label>
							<input type="text" id="nPASSW" name="nPASSW" value="%nPASSW%" maxlength="63" placeholder="Your WiFi password">
						</div>

            <div class="info-box">
							The device is %LOCALCNCT% currently connected to the %nSSID% local network %LOCALIP%. 
						</div>
						
					</div>
					
					<div class="divider"></div>
					
					<!-- Access Point Section -->
					<div class="form-section">
						<h2 class="section-title">📶 Built-in WiFi Network (Access Point)</h2>
						<p class="section-description">Configure the built-in WiFi network access point this device provides.</p>
						
						<div class="form-group">
							<label for="aSSID">Access Point SSID</label>
							<input type="text" id="aSSID" name="aSSID" value="%aSSID%" maxlength="32" placeholder="Device network name">
						</div>
						
						<div class="form-group">
							<label for="aPASSW">Access Point Password</label>
							<input type="text" id="aPASSW" name="aPASSW" value="%aPASSW%" maxlength="63" placeholder="Leave empty for open network">
						</div>
						
						<div class="form-group">
							<label for="aIP">Access Point IP Address</label>
							<input type="text" id="aIP" name="aIP" value="%aIP%" maxlength="15" placeholder="10.1.1.1">
						</div>
						
						<div class="form-group">
							<label for="aSUBNET">Subnet Mask</label>
							<input type="text" id="aSUBNET" name="aSUBNET" value="%aSUBNET%" maxlength="15" placeholder="255.255.255.0">
						</div>

						<div class="info-box">
							If you forget the built-in access point SSID or password then access the device via the USB serial interface (see below) and send the factory reset command 'F' (twice) to reset WiFi access to the device network as AISWIFI with no password.
						</div>
          </div>
					
					<div class="divider"></div>
					
					<!-- Operating Mode Section -->
					<div class="form-section">
						<h2 class="section-title">⚙️ Operating Mode</h2>
						<p class="section-description">Enable optional debug and simulation modes for troubleshooting.  The device also responds to single character commands sent using the USB serial connection - send '?' to list all command functions and view status.</p>
						
						<div class="form-group full">
							<label class="checkbox-label">
								<input type="checkbox" name="DEBUG" value="1" %DEBUG%>
								<span><strong>Debug Mode</strong></span>
							</label>
						</div>
 						<div class="info-box">
							Outputs debug/status information to the USB serial port during operation - including decoding type 1-3 AIS messages.
            </div>
						
						<div class="form-group full">
							<label class="checkbox-label">
								<input type="checkbox" name="TEST" value="1" %TEST%>
								<span><strong>Simulation Mode</strong>
							</label>
            </div>
						<div class="info-box">
							Generates simulated NMEA AIS & GPS data for testing without a radio or GPS signal.
						</div>

						<div class="form-group">
							<label for="PREAMBLE">Preamble/training bits</label>
							<select id="PREAMBLE" name="PREAMBLE">
								<option value="4" %P4%>4</option>
								<option value="8" %P8%>8</option>
								<option value="12" %P12%>12</option>
								<option value="16" %P16%>16</option>
								<option value="20" %P20%>20</option>
								<option value="24" %P24%>24</option>
							</select>
            </div>
						<div class="info-box">
							Number of AIS frame preamble/training bits required before a frame is recognised. Lower numbers increase false frame detection rate, higher increases good frame detection in noisy radio environments.
						</div>

            <div style="display:%HOPCH%;">
              <div class="form-group">
                <label for="HOP">Channel modes</label>
                <select id="HOP" name="HOP">
                  <option value="0" %H0%>Chan A</option>
                  <option value="1" %H1%>Chan B</option>
                  <option value="2" %H2%>Auto</option>
                </select>
              </div>
              <div class="info-box">
                Selects whether the single radio receiver will only listen to one AIS channel (A or B) or will hop between them ('Auto').  In low traffic/low RF noise areas a fixed channel may work well (but with slower updates), in high traffic areas Auto may work better.
              </div>
            </div>
					</div>
					
					<div class="divider"></div>
					
					<!-- Save Section -->
					<div class="form-section">
						<h2 class="section-title">💾 Save Configuration</h2>
						<p class="section-description">Apply changes.</p>
						
						<div class="info-box">
							⚠️ <strong>Note:</strong> If you have changed any network settings or TEST mode then the device will restart - you may need to reconnect to the device's WiFi network after it restarts.
						</div>
						
						<div class="button-group">
							<button type="submit" name="save" value="1" class="btn btn-primary">💾 Save Changes & Restart</button>
							<a href="http://%aIP%/map" class="btn btn-primary" style="text-decoration: none; text-align: center;">⚓ Collision Map</a>
						</div>
					</div>
				</form>
				
				<!-- Live Terminal Output -->
				<div class="terminal-section">
					<div class="terminal-title">
						<span class="status-indicator status-disconnected" id="statusIndicator"></span>
						Live System Output
					</div>
					<div class="terminal" id="terminal">
						<pre id="terminalContent"></pre>
					</div>
          <div class="info-box" id="rates"></div>
				</div>
			</div>
		</div>
		
		<script>
			// Handle browser back button
			window.onpageshow = function(event) {
				if (event.persisted) {
					window.location.reload();
				}
			};

      let terminal = document.getElementById("terminal");
			let terminalContent = document.getElementById("terminalContent");
			let statusIndicator = document.getElementById("statusIndicator");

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
            statusIndicator.className = "status-indicator status-connected";
            statusIndicator.title = "Connected";
            terminalContent.innerText = "-> CONNECTED TO AIS RECEIVER\n\n";
            terminal.style.background = "#1e1e1e";
          };

          this.ws.onmessage = (msg) => {
            console.log('Received:', msg.data);
						if (msg.data) {
              try {
                const mapData = JSON.parse(msg.data);
                // server sends JSON data, "terminal" for terminal, "rates" for rates div and "now" for an ais/gps update 
                if (mapData) { // Update from received map data if available
                  var mapText;
                  if (Object.hasOwn(mapData, "now")) { // check if map AIS/GPS data
                    if (Object.hasOwn(mapData, "our"))  // got GPS data?
                      mapText = "GPS:   " + JSON.stringify(mapData.our, null, '');
                    if (Object.hasOwn(mapData, "vessels")) {
                      for (var i = 0; i < mapData.vessels.length; i++) {
                        if (mapText.length != 0) mapText += "\n";
                        mapText += "AIS   :" + JSON.stringify(mapData.vessels[i], null,'');
                      }
                    }
                    if (Object.hasOwn(mapData, "status")) { 
                        if (mapText.length != 0) mapText += "\n";
                        mapText += "STATUS:" + JSON.stringify(mapData.status, null, '');
                    }
                    if (terminalContent.innerText.length > 8000) // reduce terminal text buffer if too large (continuous append slows browsers)
                      terminalContent.innerText = terminalContent.innerText.slice(4000); // remove 4K chrs
                    terminalContent.innerText += mapText + "\n";
                    terminal.scrollTop = terminal.scrollHeight; // Auto-scroll to bottom
                  }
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
            statusIndicator.className = "status-indicator status-disconnected";
            terminal.style.background = "#2a1a1a";
            terminalContent.innerText += "\n\n<- CONNECTION CLOSED\n";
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

      // websocket for terminal/rates (HTTP)
      const socket = new ReconnectingWebSocket("ws://" + window.location.hostname + "/ws");
		</script>
	</body>
</html>
)rawliteral";

const char style_orig_css[] = R"rawliteral(
* {
			  margin: 0;
			  padding: 0;
			  box-sizing: border-box;
			}

			html {
			  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Oxygen, Ubuntu, Cantarell, sans-serif;
			}

			body {
			  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
			  min-height: 100vh;
			  padding: 20px;
			  color: #333;
			}

			.container {
			  max-width: 900px;
			  margin: 0 auto;
			  background: white;
			  border-radius: 12px;
			  box-shadow: 0 10px 40px rgba(0, 0, 0, 0.15);
			  overflow: hidden;
			}

			.header {
			  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
			  color: white;
			  padding: 40px 20px;
			  text-align: center;
			}

			.header h1 {
			  font-size: 2.5rem;
			  margin-bottom: 10px;
			  font-weight: 600;
			  letter-spacing: -0.5px;
			}

			.header .version {
			  font-size: 0.9rem;
			  opacity: 0.9;
			  margin-top: 10px;
			}

			.content {
			  padding: 30px;
			}

			.form-section {
			  margin-bottom: 35px;
			}

			.form-section:last-child {
			  margin-bottom: 0;
			}

			.section-title {
			  font-size: 1.3rem;
			  font-weight: 600;
			  color: #667eea;
			  margin-bottom: 8px;
			  padding-bottom: 10px;
			  border-bottom: 2px solid #667eea;
			}

			.section-description {
			  font-size: 0.95rem;
			  color: #666;
			  margin-bottom: 20px;
			  line-height: 1.5;
			}

			.form-group {
			  margin-bottom: 18px;
			  display: grid;
			  grid-template-columns: 150px 1fr;
			  align-items: center;
			  gap: 15px;
			}

			.form-group.full {
			  grid-template-columns: 1fr;
			}

			.form-group label {
			  font-weight: 500;
			  color: #333;
			  font-size: 0.95rem;
			}

			.form-group input[type="text"],
			.form-group input[type="number"],
			.form-group select {
			  padding: 10px 12px;
			  border: 1px solid #ddd;
			  border-radius: 6px;
			  font-size: 0.95rem;
			  transition: border-color 0.3s, box-shadow 0.3s;
			  font-family: inherit;
			}

			.form-group input[type="text"]:focus,
			.form-group input[type="number"]:focus,
			.form-group select:focus {
			  outline: none;
			  border-color: #667eea;
			  box-shadow: 0 0 0 3px rgba(102, 126, 234, 0.1);
			}

			.form-group input[type="checkbox"] {
			  width: 18px;
			  height: 18px;
			  cursor: pointer;
			  accent-color: #667eea;
			}

			.checkbox-label {
			  display: flex;
			  align-items: center;
			  gap: 10px;
			  font-size: 0.95rem;
			  cursor: pointer;
			  grid-column: 1 / -1;
			}

			.checkbox-label input[type="checkbox"] {
			  margin: 0;
			}

			.divider {
			  border: none;
			  height: 1px;
			  background: #eee;
			  margin: 30px 0;
			}

			.button-group {
			  display: flex;
			  gap: 10px;
			  margin-top: 30px;
			}

			.btn {
			  padding: 12px 30px;
			  border: none;
			  border-radius: 6px;
			  font-size: 1rem;
			  font-weight: 500;
			  cursor: pointer;
			  transition: all 0.3s ease;
			  font-family: inherit;
			  text-transform: uppercase;
			  letter-spacing: 0.5px;
			}

			.btn-primary {
			  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
			  color: white;
			  flex: 1;
			}

			.btn-primary:hover {
			  transform: translateY(-2px);
			  box-shadow: 0 8px 20px rgba(102, 126, 234, 0.3);
			}

			.btn-primary:active {
			  transform: translateY(0);
			}

			.error-message {
			  background: #fee;
			  border-left: 4px solid #f44;
			  color: #c33;
			  padding: 15px;
			  border-radius: 4px;
			  margin-bottom: 20px;
			  font-weight: 500;
			}

			.success-message {
			  background: #efe;
			  border-left: 4px solid #4a4;
			  color: #3a3;
			  padding: 15px;
			  border-radius: 4px;
			  margin-bottom: 20px;
			  font-weight: 500;
			}

			.info-box {
			  background: #f0f4ff;
			  border-left: 4px solid #667eea;
			  padding: 12px 15px;
			  border-radius: 4px;
			  margin-bottom: 15px;
			  font-size: 0.9rem;
			  color: #555;
			  line-height: 1.5;
			}

			.terminal-section {
			  margin-top: 30px;
			  padding-top: 20px;
			  border-top: 2px solid #eee;
			}

			.terminal-title {
			  font-size: 1.1rem;
			  font-weight: 600;
			  color: #667eea;
			  margin-bottom: 15px;
			}

			.terminal {
			  background: #1e1e1e;
			  color: #0f0;
			  font-family: 'Monaco', 'Courier New', monospace;
			  padding: 15px;
			  border-radius: 6px;
			  height: 300px;
			  overflow-y: auto;
			  white-space: pre-wrap;
			  word-wrap: break-word;
			  font-size: 0.7em;
			  line-height: 1.5;
			  border: 1px solid #333;
			  box-shadow: inset 0 2px 4px rgba(0, 0, 0, 0.2);
			  display: flex;
			  flex-direction: column-reverse;
			}

			.terminal pre {
			  white-space: pre-wrap;
			  word-break: break-all;
			  margin: 0;
			}

			.status-indicator {
			  display: inline-block;
			  width: 12px;
			  height: 12px;
			  border-radius: 50%;
			  margin-right: 8px;
			}

			.status-connected {
			  background: #4a4;
			  animation: pulse 2s infinite;
			}

			.status-disconnected {
			  background: #a44;
			}

			@keyframes pulse {
			  0%,
			  100% {
			    opacity: 1;
			  }
			  50% {
			    opacity: 0.5;
			  }
			}

			@media (max-width: 600px) {
			  .form-group {
			    grid-template-columns: 1fr;
			  }

			  .header h1 {
			    font-size: 1.8rem;
			  }

			  .content {
			    padding: 20px;
			  }

			  .terminal {
			    height: 250px;
			  }

			  canvas {
			    max-width: 100%;
			    height: auto;
			  }
			}

			canvas {
			  display: block;
			  max-width: 100%;
			  margin-bottom: 20px;
			  border: 1px solid #ddd;
			  border-radius: 6px;
			}

			.vessel-popup {
			  position: fixed;
			  top: 20px;
			  right: 20px;
			  z-index: 10;
			  width: min(360px, calc(100vw - 40px));
			  max-height: calc(100vh - 40px);
			  overflow-y: auto;
			  padding: 18px;
			  background: #fff;
			  border: 1px solid #bbb;
			  border-radius: 6px;
			  box-shadow: 0 4px 18px rgba(0, 0, 0, 0.3);
			}

			.vessel-popup[hidden] {
			  display: none;
			}

			.vessel-popup-header {
			  display: flex;
			  align-items: center;
			  justify-content: space-between;
			  gap: 12px;
			  margin-bottom: 12px;
			}

			.vessel-popup-header h2 {
			  margin: 0;
			  font-size: 1.1rem;
			}

			.vessel-popup-close {
			  border: 0;
			  background: transparent;
			  font-size: 1.5rem;
			  line-height: 1;
			  cursor: pointer;
			}

			.vessel-popup-row {
			  display: grid;
			  grid-template-columns: minmax(110px, 42%) 1fr;
			  gap: 8px;
			  padding: 5px 0;
			  border-top: 1px solid #eee;
			  word-break: break-word;
			}

			.vessel-popup-label {
			  font-weight: 600;
			}
)rawliteral";

// https://html-css-js.com/css/compressor/
const char style_css[] = R"rawliteral(
@keyframes pulse{0%,to{opacity:1}50%{opacity:.5}}*{margin:0;padding:0;box-sizing:border-box}html{font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Oxygen,Ubuntu,Cantarell,sans-serif}body{min-height:100vh;padding:20px;color:#333}.container{max-width:900px;margin:0 auto;background:#fff;border-radius:12px;box-shadow:0 10px 40px rgba(0,0,0,.15);overflow:hidden}.header,body{background:linear-gradient(135deg,#667eea 0,#764ba2 100%)}.header{color:#fff;padding:40px 20px;text-align:center}.header h1{font-size:2.5rem;margin-bottom:10px;font-weight:600;letter-spacing:-.5px}.header .version{font-size:.9rem;opacity:.9;margin-top:10px}.content{padding:30px}.form-section{margin-bottom:35px}.form-section:last-child{margin-bottom:0}.section-title{font-size:1.3rem;font-weight:600;color:#667eea;margin-bottom:8px;padding-bottom:10px;border-bottom:2px solid #667eea}.section-description{font-size:.95rem;color:#666;margin-bottom:20px;line-height:1.5}.form-group{margin-bottom:18px;display:grid;grid-template-columns:150px 1fr;align-items:center;gap:15px}.form-group.full{grid-template-columns:1fr}.form-group label{font-weight:500;color:#333;font-size:.95rem}.form-group input[type=number],.form-group input[type=text],.form-group select{padding:10px 12px;border:1px solid #ddd;border-radius:6px;font-size:.95rem;transition:border-color .3s,box-shadow .3s;font-family:inherit}.form-group input[type=number]:focus,.form-group input[type=text]:focus,.form-group select:focus{outline:0;border-color:#667eea;box-shadow:0 0 0 3px rgba(102,126,234,.1)}.form-group input[type=checkbox]{width:18px;height:18px;cursor:pointer;accent-color:#667eea}.checkbox-label{display:flex;align-items:center;gap:10px;font-size:.95rem;cursor:pointer;grid-column:1/-1}.checkbox-label input[type=checkbox]{margin:0}.divider{border:0;height:1px;background:#eee;margin:30px 0}.button-group{display:flex;gap:10px;margin-top:30px}.btn{padding:12px 30px;border:0;border-radius:6px;font-size:1rem;font-weight:500;cursor:pointer;transition:all .3s ease;font-family:inherit;text-transform:uppercase;letter-spacing:.5px}.btn-primary{background:linear-gradient(135deg,#667eea 0,#764ba2 100%);color:#fff;flex:1}.btn-primary:hover{transform:translateY(-2px);box-shadow:0 8px 20px rgba(102,126,234,.3)}.btn-primary:active{transform:translateY(0)}.error-message,.success-message{padding:15px;border-radius:4px;margin-bottom:20px;font-weight:500}.error-message{background:#fee;border-left:4px solid #f44;color:#c33}.success-message{background:#efe;border-left:4px solid #4a4;color:#3a3}.info-box{background:#f0f4ff;border-left:4px solid #667eea;padding:12px 15px;border-radius:4px;margin-bottom:15px;font-size:.9rem;color:#555;line-height:1.5}.terminal-section{margin-top:30px;padding-top:20px;border-top:2px solid #eee}.terminal-title{font-size:1.1rem;font-weight:600;color:#667eea;margin-bottom:15px}.terminal{background:#1e1e1e;color:#0f0;font-family:"Monaco","Courier New",monospace;padding:15px;border-radius:6px;height:300px;overflow-y:auto;white-space:pre-wrap;word-wrap:break-word;font-size:.7em;line-height:1.5;border:1px solid #333;box-shadow:inset 0 2px 4px rgba(0,0,0,.2);display:flex;flex-direction:column-reverse}.terminal pre{white-space:pre-wrap;word-break:break-all;margin:0}.status-indicator{display:inline-block;width:12px;height:12px;border-radius:50%;margin-right:8px}.status-connected{background:#4a4;animation:pulse 2s infinite}.status-disconnected{background:#a44}@media (max-width:600px){.form-group{grid-template-columns:1fr}.header h1{font-size:1.8rem}.content{padding:20px}.terminal{height:250px}canvas{max-width:100%;height:auto}}canvas{display:block;max-width:100%;margin-bottom:20px;border:1px solid #ddd;border-radius:6px}.vessel-popup{position:fixed;top:20px;right:20px;z-index:10;width:min(360px,calc(100vw - 40px));max-height:calc(100vh - 40px);overflow-y:auto;padding:18px;background:#fff;border:1px solid #bbb;border-radius:6px;box-shadow:0 4px 18px rgba(0,0,0,.3)}.vessel-popup[hidden]{display:none}.vessel-popup-header{display:flex;align-items:center;justify-content:space-between;gap:12px;margin-bottom:12px}.vessel-popup-header h2{margin:0;font-size:1.1rem}.vessel-popup-close{border:0;background:0 0;font-size:1.5rem;line-height:1;cursor:pointer}.vessel-popup-row{display:grid;grid-template-columns:minmax(110px,42%) 1fr;gap:8px;padding:5px 0;border-top:1px solid #eee;word-break:break-word}.vessel-popup-label{font-weight:600}
)rawliteral";

const char map_html[] = R"rawliteral(
<!DOCTYPE HTML>
<html xmlns="http://www.w3.org/1999/xhtml" lang="en">
	<head>
		<meta charset="utf-8"/>
		<meta name="viewport" content="width=device-width, initial-scale=1">
		<link rel="icon" href="data:,">
    <link rel="stylesheet" type="text/css" href="style.css">
		<title>AIS Collision Avoidance Map</title>
	</head>
	<body>
		<div class="container">
			<div class="header">
				<h1>⚓ Collision Map</h1>
				<div class="version">Collision Avoidance • v%VERSION% © John Robertson 2026</div>
			</div>

      <!-- Error Display -->
			<div class="error-message" style="display:%ERR%">⚠️ %ERRSTR%</div>

			<div class="content">
				<canvas id="radar" width="800" height="800"></canvas>
				<div id="vesselPopup" class="vessel-popup" hidden>
					<div class="vessel-popup-header">
						<h2 id="vesselPopupTitle">Vessel information</h2>
						<button id="vesselPopupClose" class="vessel-popup-close" type="button" aria-label="Close vessel information">&times;</button>
					</div>
					<div id="vesselPopupData"></div>
				</div>
        
				<div class="info-box">
					Orange/red vessels are on a collision course (estimated time/CPA shown). Red vessel will reach CPA first. Yellow-green vessels are medium risk (will pass within CPA x 1.5). Dashed vessel arrows are vessels with estimated positions. Your vessel exclusion zone track is shown (based on the the closest point of approach specified).  Click/tap a vessel to view more information (or centre vessel to see your current position).
				</div>
				<div class="map-settings">
          <div class="form-group">
						<label for="MAPSIZE">Map size (nm)</label>
						<input type="number" id="MAPSIZE" name="MAPSIZE" value="%MAPSIZE%" min="1" max="20" step="1">
					</div>
          <div class="info-box">
					  Collision warning map size (1 to 20 nautical miles radius). Only vessels within this distance (from your current position) will be shown on the collision avoidance map.
					</div>

					<div class="form-group">
						<label for="CPA">Minimum CPA (nm)</label>
						<input type="number" id="CPA" name="CPA" value="%CPA%" min="0.01" max="19.99" step="0.01">
					</div>
					<div class="info-box">
						Minimum distance in nautical miles (0.01-20) at the closest point of approach that will trigger a collision warning. Vessels with a CPA less than this will show as red/orange.
					</div>

    			<div id="status"></div>

          <div id="geoVal"></div>
          <div id="geoStatus"></div>

				</div>
			</div>
    </div>
		
    <script type="text/javascript" src="map.js"></script>
		<script>
			for (const setting of document.querySelectorAll("#MAPSIZE, #CPA")) {
				setting.addEventListener("change", async function() {
					const body = new URLSearchParams();
					body.set(this.name, this.value);
					const response = await fetch("/map", {
						method: "POST",
						headers: { "Content-Type": "application/x-www-form-urlencoded" },
						body
					});
					if (response.ok)
						window.location.reload();
				});
			}
		</script>

  </body>
</html>
)rawliteral";


const char map_js[] = R"rawliteral(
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
)rawliteral";

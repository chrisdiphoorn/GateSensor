const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
  <html lang="en">
  <head>
    <meta charset="UTF-8">
    <meta name="mobile-web-app-capable" content="yes">
    <meta name="theme-color" content="#1a5ca9">
	  <meta name="msapplication-navbutton-color" content="#1a5ca9">
	  <meta name="msapplication-starturl" content="/">
	  <meta name="application-name" content="ESP32 Gate Sensor">
    <meta name="description" content="ESP32 Gate Sensor">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <link rel="preload" fetchpriority="high" as="image" type="image/x-icon" href="/favicon.ico">    
    <title>GateSensor</title>
    <style>
      :root {
        --logs-header: #333;
      }

      h2 {font-family: Verdana, Geneva, sans-serif; font-size: 3.0rem; vertical-align: middle;}
      p {font-size: 3.0rem;}
      body {font-family: Verdana, Geneva, sans-serif; max-width: 920px; margin:0px auto; padding-bottom: 25px;}
     
      .card { background: white; padding: 30px; border-radius: 8px; box-shadow: 0 8px 20px rgba(0,0,0,0.15); width: auto; max-width: 1080px; }
      
      .switch {position: relative; display: inline-block; width: 220px; height: 78px; } 
      .switch input {display: none;}

      .slider {
        -webkit-appearance: none;
        position: absolute;
        top: 0;
        left: 0;
        right: 0;
        bottom: 0;
        height: 100%%;
        width: 100%%;
        max-width: 130px;
        background-color: #2196F3;
        border-radius: 34px;
        border: 2px solid #39a1f4;
        box-shadow: 0 2px 5px rgba(0, 0, 0, 0.2);
      }

      .slider:before {
        -webkit-appearance: none;
        appearance: none;
        height: 52px;
        width: 52px;
        left: 6px;
        bottom: 10px;
        position: absolute;
        content: "";
        background-color: #fff;
        -webkit-transition: .4s;
        transition: .4s;
        border-radius: 68px;
        border: 2px solid #fff;
        box-shadow: 0 2px 5px rgba(0, 0, 0, 0.2);
      }

      .Yslider {
        -webkit-appearance: none;
        position: absolute;
        top: 0;
        left: 0;
        right: 0;
        bottom: 0;
        height: 100%%;
        width: 100%%;
        max-width: 130px;
        background-color: #F1C40F;
        border-radius: 34px;
        border: 2px solid #FFD700;
        box-shadow: 0 2px 5px rgba(0, 0, 0, 0.2);
      }

      .Yslider:before {
        -webkit-appearance: none;
        appearance: none;
        position: absolute;
        content: "";
        height: 52px;
        width: 52px;
        left: 6px;
        bottom: 10px;
        background-color: #fff;
        -webkit-transition: .4s;
        transition: .4s;
        border-radius: 68px;
        border: 2px solid #fff;
        box-shadow: 0 2px 5px rgba(0, 0, 0, 0.2);
      }

      input:checked+.slider {
        background-color: #ccc;
      }

      input:checked+.slider:before {
        -webkit-transform: translateX(52px);
        -ms-transform: translateX(52px);
        transform: translateX(52px);
      }

      input:checked+.Yslider {
        background-color: #ccc;
      }

      input:checked+.Yslider:before {
        -webkit-transform: translateX(52px);
        -ms-transform: translateX(52px);
        transform: translateX(52px);
      }

      .refresh-button { background-color: var(--logs-header); color: white; cursor: pointer; border: none;outline: inherit; margin-right: 20px;}
      .refresh-button:hover img { opacity: 0.7; }
      
      .item-inline {
        font-family: Verdana, Geneva, sans-serif;
        display: inline-block;
        align-items: center;
        vertical-align: middle;
        margin: 5px;
        padding: 14px; 
      }
      .slider-inline {
        font-family: Verdana, Geneva, sans-serif;
        display: inline-block;
        align-items: center;
        vertical-align: middle;
        margin: 5px;
        padding: 14px;
      }

      .inline-metric {
        display:flex;
        text-align: left;
        vertical-align: middle;
        box-sizing: border-box; 
        align-items: center;
      }
      
      .inline-switch {
        display: flex;
        text-align: left;
        vertical-align: middle;
        box-sizing: border-box;
        align-items: center;
      }
      .rounded-box-red {
         background-color: #BC4749 !important;  /* Red */
         border: 2px solid #D94008 !important;
      }
      .rounded-box {
         font-family: Verdana, Geneva, sans-serif;
         border: 2px solid #81c225;   /* Defines the border style, width, and color */
         border-radius: 12px;         /* Rounds the corners */
         background-color: #6A994E;   /* Green  https://coolors.co/386641-6a994e-a7c957-f2e8cf-bc4749 */
         height: 80px;
         color: white;
         padding: 8px;                /* Adds space between the text and the border */
         text-align: center;
         box-shadow: 0 2px 5px rgba(0,0,0,0.2); /* Makes it look like a button */
         display: flex;
         justify-content: center;
         align-items: center;
         width: 210px;
      }
      .switch-box {
        font-family: Verdana, Geneva, sans-serif;
        color: white;
        width:290px;
        padding: 8px;
        text-align: center;
        display: flex;
        justify-content: center;
        align-items: center;
      }
      .log-container {
        display: flex;
        flex-direction: column;
        border: 1px solid #ccc;       /* Optional: for visual definition of the container */
        border-radius: 4px;           /* Rounded just a little */
        width: auto;
        height: 300px;                /* Defines the total height of the viewport */
        overflow-y: auto;             /* Allows the entire container to scroll if needed, though sticky header handles most common case */
        overflow-x: hidden;
        position: relative;           /* Needed for the sticky header to work correctly within this context */
      }

      .log-header {
        display: flex; 
        font-family: Verdana, Geneva, monospace;
        font-size: 14px;
        font-weight: normal;
        color: white;
        background-color: var(--logs-header);
        width: 100%%;
        align-items: center; 
        padding: 5px;
        justify-content: space-between; 
        position: sticky;             /* The key property: makes the header stick at the top of its parent container */
        top: 0; 
        z-index: 10;                  /* Ensures the header sits above the log messages when scrolling */
      }
      
      .log-footer {
        display: flex; 
        font-family: "Lucida Console", "Courier New", monospace;
        font-weight: normal;
        font-size: 12px;
        background-color: var(--logs-header);
        color: white;
        width: 100%%;
        padding: 5px;
        margin-top: auto;             /* Pushes the footer to the bottom */
        vertical-align: middle;
        position: sticky;             /* The key property: makes the header stick at the top of its parent container */
        bottom: 0; 
        z-index: 10;                  /* Ensures the header sits above the log messages when scrolling */
        white-space: nowrap;
      }
      .log-messages { padding: 10px; flex 1;}
      .log-messages p { margin: 0 0 5px 0; white-space: nowrap; font-size: 10px; font-family: "Lucida Console", "Courier New", monospace; white-space: pre; /* Forces HTML to keep all spaces */}

      .gate-panel {
        display: flex;
        flex-wrap: wrap;                      /* Allows wrapping to new lines */
        gap: 40px;                            /* Sets 40px spacing between all items */
        justify-content: flex-start;          /* Align to the left */
        flex-direction: row;                  /* Default: main axis runs from left to right */
        padding: 20px;
        max-width: 1080px;
        margin: auto;
      }
      .gatestatus {
        font-size: 10pt;
        font-weight: normal;
        margin-top: 4px; /* Adds a tiny gap between the Gate ID and the Status */
      }
      .gate {
       font-name: "verdada";
        font-size: 32px;
      }
      .boxstatus {
        font-size: 10pt;
        font-weight: normal;
        margin-top: 4px; /* Adds a tiny gap between the Box ID and the status */
      }
      .weather-panel {
        display: flex;
        flex-wrap: wrap;
        justify-content: flex-start;          /* Aligns items to the start of the main axis */
        flex-direction: row;                  /* Default: main axis runs from left to right */
        justify-content: space-around;
        align-items: center;
        background: #f4f4f4;
        padding: 20px;
        border-radius: 10px;
        max-width: 1080px;
        margin: auto;
      }
      .rounded-sensor-box {
         font-family: Verdana, Geneva, sans-serif;
         border: 2px solid #73AD21;           /* Defines the border style, width, and color */
         border-radius: 8px;                  
         background-color: white;
         color: black;
         padding: 8px;                        /* Adds space between the text and the border */
         text-align: center;
         max-width: 180px;
         margin: 10px;
      }
      .metric {
        text-align: center;
        box-sizing: border-box; 
        flex: 1 1 180px; /* Ensures equal width for all blocks */
      }

      .label {
        display: block;
        font-size: 0.9rem;
        color: #666;
        text-transform: uppercase;
      }
      .detail {
        display: flex;
        flex-direction: row; 
        font-size: 0.5rem;
        color:white;
        padding: 2px;
        vertical-align: middle;
      }
      .value {
        display: block;
        font-size: 1.5rem;
        font-weight: bold;
        color: #333;
        display: inline-block;
      }
      .card-label {
        color: #666;
        padding-right:18px;
        line-height:80%%;
        width: 105px;
        text-align: right;
      }
      .main-container {
        display: flex;
        justify-content: flex-start;
        flex-direction: column; 
        margin: 39.84px;
      }
      .header-item{
        padding 10px;
      }
      .header-container {
        font-family: Verdana, Geneva, sans-serif; 
        font-size: 3.0rem;
        font-weight: bold;
        display: flex;
        align-items: center; /* This vertically centers the items */
        gap: 10px; /* Adds space between the image and the h2 */
      }
      .favicon-icon {
        width: 46px;  /* Adjust size as needed */
        height: 46px;
      }
      .version {
        font-size: 10px;
        padding-left: 60px;
        padding-bottom: 12px;
      }
      .cent {
        font-size: 13px;
        display: inline-block;
        vertical-align: top;
        padding-top:4px;
      }
      .buttonLabel {
        font-size: 13px;
        margin-left: 5px;
      }
      .buttonGate {
        display: flex;
        flex-direction: row; 
        align-items: center;
        font-weight: normal;
        font-name: "verdada";
        font-size: 32px;
      }
      .hidden {
          display: none;
      }
      .autoclose {
        font-size: 14px;
        font-weight: normal;
        text-align: center;
        align-items: center;
      }
    </style>
  </head>
  <body>
    <main role="main">
    <div class="main-container">
      <div class="header-container">
        <img src="/favicon.ico" alt="Icon" class="header-item favicon-icon" width="46" height="46">
        <div class="header-item">%HOSTNAME%</div>
      </div>
      <div class="version">%VERSION%</div>
    </div>
    <div class="card">
        <div class="gate-panel">
          <h1>
          <div class="inline-metric">
            <div class="card-label">Gate&nbsp;</div>
            <div class="rounded-box" id="gatecolor">
               <div class="item-inline">
                  <div id="gate" name="gate"></div>
                  <div id="gatestatus" name="gatestatus" class="gatestatus"></div>
               </div>
            </div>
          </div>
          </h1>
          <h1>
          <div class="inline-metric">
            <div class="card-label">&nbsp;Box&nbsp;</div>
            <div class="rounded-box" id="boxcolor">
               <div id="box" name="box"></div>
               <div id="boxdur" name="boxdur" class="boxstatus"></div>
            </div>
          </div>
          </h1>
        </div>
        </BR>
        </BR>
        <div class="gate-panel">
          <h1>
            <div class="inline-switch">
              <div class="switch-box">
                <div class="card-label" id="switchtype">OPEN</div>
                  <label class="switch">
                    <input id="Switch" type="checkbox">
                    <span id="slider" class="slider"></span>
                  </label>
                </div>
              </div>
            </h1>  
            <h1>
            <div id="hideauto" class="inline-switch">
              <div class="switch-box">
                <div class="card-label" id="switchauto">Open <span class="autoclose">Auto Close</span></div>
                  <label class="switch">
                    <input id="AutoClose" type="checkbox">
                    <span id="autoslider" class="Yslider"></span>
                  </label>
                </div>
            </div>
            </h1>
          </div>
        </div>
      </div>
      </BR>
      <div class="weather-panel">
        <div class="metric rounded-sensor-box" >
          <span class="label">Temperature</span>
          <span class="value" id="temp">0<div class ="cent">&nbsp;&deg;C</div></span>
        </div>
        <div class="metric rounded-sensor-box">
          <span class="label">Humidity</span>
          <span class="value" id="humidity">0<div class ="cent">&nbsp;&percnt;</div></span>
        </div>
        <div class="metric rounded-sensor-box">
          <span class="label">Pressure</span>
          <span class="value" id="pressure">0<div class ="cent">&nbsp;hPa</div></span>
        </div>
        <div class="metric rounded-sensor-box">
          <span class="label">Gate Opened</span>
          <span class="value" id="lastopen">&nbsp;</span>
        </div>
        <div class="metric rounded-sensor-box">
          <span class="label">Gate Closed</span>
          <span class="value" id="lastclosed">&nbsp;</span>
        </div>
         <div class="metric rounded-sensor-box">
          <span class="label">Box Opened</span>
          <span class="value" id="boxopen">&nbsp;</span>
        </div>
        <div class="metric rounded-sensor-box">
          <span class="label">Box Closed</span>
          <span class="value" id="boxclosed">&nbsp;</span>
        </div>
        <div class="metric rounded-sensor-box">
          <span class="label">Device Time</span>
          <span class="value" id="currenttime">&nbsp;</span>
        </div>
      </div>
      </BR>
    </main>  

    <div id="logcontainer" name="logcontainer" class="log-container">
      <div class="log-header"><span>&nbsp;Log Messages</span>
        <button id="refreshBtn" alt="Refresh Logs" class="refresh-button" aria-label="Refresh">
          <svg fill="#ffffff" version="1.1" id="Capa_1" xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="18px" height="18px" viewBox="0 0 487.23 487.23" xml:space="preserve">
          <g>
	          <g>
		          <path d="M55.323,203.641c15.664,0,29.813-9.405,35.872-23.854c25.017-59.604,83.842-101.61,152.42-101.61
			          c37.797,0,72.449,12.955,100.23,34.442l-21.775,3.371c-7.438,1.153-13.224,7.054-14.232,14.512
			          c-1.01,7.454,3.008,14.686,9.867,17.768l119.746,53.872c5.249,2.357,11.33,1.904,16.168-1.205
			          c4.83-3.114,7.764-8.458,7.796-14.208l0.621-131.943c0.042-7.506-4.851-14.144-12.024-16.332
			          c-7.185-2.188-14.947,0.589-19.104,6.837l-16.505,24.805C370.398,26.778,310.1,0,243.615,0C142.806,0,56.133,61.562,19.167,149.06
			          c-5.134,12.128-3.84,26.015,3.429,36.987C29.865,197.023,42.152,203.641,55.323,203.641z"/>
		          <path d="M464.635,301.184c-7.27-10.977-19.558-17.594-32.728-17.594c-15.664,0-29.813,9.405-35.872,23.854
			          c-25.018,59.604-83.843,101.61-152.42,101.61c-37.798,0-72.45-12.955-100.232-34.442l21.776-3.369
			          c7.437-1.153,13.223-7.055,14.233-14.514c1.009-7.453-3.008-14.686-9.867-17.768L49.779,285.089
			          c-5.25-2.356-11.33-1.905-16.169,1.205c-4.829,3.114-7.764,8.458-7.795,14.207l-0.622,131.943
			          c-0.042,7.506,4.85,14.144,12.024,16.332c7.185,2.188,14.948-0.59,19.104-6.839l16.505-24.805
			          c44.004,43.32,104.303,70.098,170.788,70.098c100.811,0,187.481-61.561,224.446-149.059
			          C473.197,326.043,471.903,312.157,464.635,301.184z"/>
	          </g>
          </g>
        </svg>
      </button>
      </div>
      <div id="logs" name="logs" class="log-messages"></div>
      <div class="log-footer"><span>HEAP Free:&nbsp;</span><div id="freeheap"></div><span>&nbsp;&nbsp;Blocks:&nbsp;</span><div id="freeblock"></div></div>
      <div hidden id="refreshlogs"></div>
    </div>
  </body>
  </html>
  <script>
  
    // Generate a quick random ID for this specific tab session
    let tabSessionId = Math.random().toString(36).substring(2, 15);

    let userRegistered = false;
    let userToken;
    let lastHash;
    const siteHostname = window.location.origin;
    let lastScrollHeight = 0;

    //const scrollParent = document.getElementById('logcontainer');
    //const messageContainer = document.getElementById('logs');
    const parser = new DOMParser();

	  window.addEventListener('pageshow', function(event) {
      // Check if the page was loaded from the browser cache
      if (event.persisted || (window.performance && window.performance.navigation.type === 2)) {
			  if (tabSessionId == "") tabSessionId = Math.random().toString(36).substring(2, 15);
        registerUser();
      }
	  });

	  function terminateSession() {
      const url = '/terminate?clientId=' + tabSessionId;
      navigator.sendBeacon(url);
      tabSessionId = '';
    }

    // Use pagehide as the primary trigger, beforeunload as fallback
    window.addEventListener('pagehide', terminateSession);
    window.addEventListener('beforeunload', terminateSession);

    // Setup Listeners for User Interactions
    const btnRefresh = document.getElementById('refreshBtn');
    let btnRefreshRunning = false;
    btnRefresh.addEventListener('click', function() {
      if (btnRefreshRunning == false) {
        getLogs();
      }
    });

    const pressBtn = document.getElementById('Switch');
    pressBtn.addEventListener('change', function() {
      toggleCheckbox(pressBtn);
    });

    const autoPressBtn = document.getElementById('AutoClose');
    autoPressBtn.addEventListener('change', function() {
      toggleCheckbox(autoPressBtn);
    });


    //const headers = new Headers();    // Add other necessary headers...
    //headers.delete('Authorization');  // Delete the Authorization header
    
    const gateElement = document.getElementById('gate');
    const gateColorElement = document.getElementById('gatecolor');
    const boxColorElement = document.getElementById('boxcolor');
    const gateElementStatus = document.getElementById('gatestatus');
    const switchTypeElement = document.getElementById('switchtype');
    const switchAutoElement = document.getElementById('hideauto');

    function updateSwitchType() {
        const gateText = gateElement.textContent.trim();
        const gateStatus = gateElementStatus.textContent.trim();

        // Find the very first child node (which is the "Gate " text node)
        const firstChildNode = switchTypeElement.childNodes[0];
  
        if (firstChildNode && firstChildNode.nodeType === Node.TEXT_NODE) {
            if(gateText == "OPEN") {
              gateColorElement.classList.add('rounded-box-red');
            }
            if(gateText == "CLOSED") {
              gateColorElement.classList.remove('rounded-box-red');
            }
            targetText = ""
            if(gateText == "OPEN") {
                targetText = "Close"
                switchAutoElement.classList.add("hidden");
     
            } else {
                targetText = "Open"
                switchAutoElement.classList.remove("hidden");
            }

            if (firstChildNode.nodeValue !== targetText) {
                firstChildNode.nodeValue = targetText;
            }

        }
    }

    // Observe for Gate Status change
    const observer = new MutationObserver(updateSwitchType);
    observer.observe(gateElement, { characterData: true, childList: true, subtree: true });

    // Observe New Log Messages
    const logObserver = new MutationObserver(() => {
        const scrollParent = document.getElementById('logcontainer');
        if (!scrollParent) return;

        // Calculate how tall the container WAS before these mutations rendered
        if (lastScrollHeight === 0) {
          lastScrollHeight = scrollParent.scrollHeight;
        }

        // Determine if the user was near the bottom BEFORE the new lines arrived
        const threshold = 50;
        const currentScrollPosition = scrollParent.scrollTop + scrollParent.clientHeight;
        const wasAtBottom = (lastScrollHeight - currentScrollPosition) <= threshold;

        requestAnimationFrame(() => {
            // Update baseline height to the new size
            lastScrollHeight = scrollParent.scrollHeight;

            // If they were at the bottom before the batch, snap them down now
            if (wasAtBottom) {
                scrollParent.scrollTop = scrollParent.scrollHeight;
            }
        }); 
    });

    // Start watching the message container
    const messageContainer = document.getElementById('logs');
    if (messageContainer) {
        // Prime the baseline height right before we start observing
        const scrollParent = document.getElementById('logcontainer');
        if (scrollParent) lastScrollHeight = scrollParent.scrollHeight;

        logObserver.observe(messageContainer, { 
          childList: true,      // Watches for single or multiple log rows being added
          subtree: true,        
          characterData: true   
        });
    }

    // Toggle Slider Switch Internal Colour and Request Gate Button to Switch
    async function toggleCheckbox(element) {
      if (!element.checked) return;

      element.style.backgroundColor = '#ccc';
      let thelink = "";

      if (element.id === 'AutoClose') {
        thelink = "pressbutton?autoclose=true";
      } else if (element.id === 'Switch') {
        thelink = "pressbutton";
      }

      // Visual timeout to revert the checkbox UI if things take too long
      const autoOffTimer = setTimeout(() => {
        element.checked = false;
        element.style.backgroundColor = '#2196F3';
      }, 900);

      // Isolated reusable network request block
      async function makeRequest() {
        const controller = new AbortController();
        const timeoutId = setTimeout(() => controller.abort(), 5000);

        try {
          const response = await fetch(`${siteHostname}/${thelink}`, {
            method: 'GET',
            headers: { 'auth': userToken }, // Always grabs the latest global userToken
            signal: controller.signal
          });
          clearTimeout(timeoutId);
          return response;
        } catch (error) {
          clearTimeout(timeoutId);
          throw error;
        }
      }

      try {
        // Attempt 1
        let response = await makeRequest();

        // If 401, re-register and try one more time
        if (response.status === 401) {
          userRegistered = false;
          console.log("Session expired. Re-Registering...");
      
          await registerUser(); // Pauses here until registerUser() calls resolve()
      
          console.log("Retrying request with new token...");
          response = await makeRequest(); // Attempt 2
      
          if (response.status === 401) {
            console.error("Retry also failed with 401. Giving up.");
            throw new Error("Unauthorized after retry");
          }
        }

      } catch (error) {
        console.error('Network error, timeout, or auth failure:', error);
        clearTimeout(autoOffTimer); 
        element.checked = false;
        element.style.backgroundColor = '#2196F3';
      }
    }
    
    // Keep track of active streams so we can clear them properly
    let source = null;
    let logsource = null;

    // Initialize the streams on page load, or restart them after registration
    function initEventStreams() {
        // Clean up any existing instances to free up ESP32 TCP sockets
        if (source) source.close();
        if (logsource) logsource.close();

        // Open clean, new connections
        source = new EventSource(siteHostname + '/events');
        logsource = new EventSource(siteHostname + '/logs');

        // ATTACH MAIN EVENT STREAM LISTENER
        source.addEventListener('events', function(e) {
            if (!e.data.includes('RESET')) {
                let newHash = hashCode(e.data);
                if (lastHash != newHash) {
                    var data = e.data.split('|');

                    document.getElementById('gate').innerHTML = data[0];
                    document.getElementById('gatestatus').innerHTML = data[1];
                    document.getElementById('temp').innerHTML = data[2] + '<div class="cent">&nbsp;&deg;C</div>';
                    document.getElementById('humidity').innerHTML = data[3] + '<div class="cent">&nbsp;&percnt;</div>';
                    document.getElementById('pressure').innerHTML = data[4] + '<div class="cent">&nbsp;hPa</div>';
                    document.getElementById('lastopen').innerHTML = data[5] + "&nbsp;";
                    document.getElementById('lastclosed').innerHTML = data[6] + "&nbsp;";
                    document.getElementById('freeheap').innerHTML = "<b>" + formatWithCommas(data[7]) + "</b> bytes";
                    document.getElementById('freeblock').innerHTML = "<b>" + formatWithCommas(data[8]) + "</b> bytes";
                    document.getElementById('currenttime').innerHTML = data[9];
                    //document.getElementById('devicefulltime').innerHTML = data[10];
                    document.getElementById('refreshlogs').innerHTML = data[11].trim();
                    document.getElementById('box').innerHTML = data[12];
                    document.getElementById('boxopen').innerHTML = data[13] + "&nbsp;";
                    document.getElementById('boxclosed').innerHTML = data[14] + "&nbsp;";
                    const boxdur = document.getElementById('boxdur') 
                    if (boxdur) {
                      if(data[15]) {
                        boxdur.innerHTML = data[15] + "&nbsp;";
                      }
                    }
                    lastHash = newHash;
                }
            } else {
                console.log("RESET received. Shutting down streams to re-register...");
            
                // Instantly close both streams so the browser doesn't spam 'failed loading' errors
                source.close();
                logsource.close();
            
                // Safely register the user and request a new token
                registerUser();
            }
        }, false);

        // ATTACH THE LOGS LISTENER (YOUR LOG PARSER)
        logsource.addEventListener('logs', function(e) {
            const logs = document.getElementById("logs");
            const data = e.data;
            if (logs) {
                const doc = parser.parseFromString(data, 'text/html');
                const paragraphs = doc.querySelectorAll('p');

                paragraphs.forEach((p, index) => {
                  const newItem = document.createElement('p');
                  newItem.textContent = p.textContent;
                  logs.appendChild(newItem);
                });
            }
        }, false);

        // Mute console noise if the ESP32 reboots unexpectedly
        source.onerror = function() {
            if (source.readyState === EventSource.CONNECTING) {
                console.log("ESP32 data events disconnected. Reconnecting...");
            }
        };
        logsource.onerror = function() {
            if (logsource.readyState === EventSource.CONNECTING) {
                console.log("ESP32 log events disconnected. Reconnecting...");
            }
        };
    }

    // Upon page load Register the Web session and get a Token
    function registerUser() {
    
      return new Promise(async (resolve) => {
        const controller = new AbortController();
        const timeoutId = setTimeout(() => controller.abort(), 5000);

        try {
          const response = await fetch(`${siteHostname}/register?clientId=${tabSessionId}`, {
            method: 'GET',
            headers: { "Content-Type": "text/plain; charset=UTF-8" },
            signal: controller.signal
          });

          clearTimeout(timeoutId);

          if (response.ok) {
            userToken = await response.text();
            userRegistered = true;
            console.log("New Web Session Token acquired:", userToken);
        
            initEventStreams();
            resolve(userToken); // ✅ Unblocks the waiting checkbox function
          } else {
            throw new Error(`Server returned status ${response.status}`);
          }

        } catch (error) {
          clearTimeout(timeoutId);
          console.error("Registration failed or timed out. Retrying in 1 second...", error.message);
          // Wait 1 second, then try again and pass the ultimate success up the chain
          setTimeout(() => registerUser().then(resolve), 2000);
        }
      });
      
    }

    async function getLogs() {
      btnRefreshRunning = true;
      showHourglass();
      const logs = document.getElementById("logs")
      const controller = new AbortController();
      const timeoutId = setTimeout(() => controller.abort(), 5000);

      try {
        const response = await fetch("/logmessages", {
          headers: { 'auth': userToken },
          priority: 'high', // Hint to browser to move this to the front of the queue
          signal: controller.signal
        });
    
        clearTimeout(timeoutId); // Stop the timer if we succeed!

        if (!response.ok) throw new Error(`HTTP ${response.status}`);

        const text = await response.text();
    
        if (logs) {
          logs.replaceChildren(); // Faster than a while loop
          logs.innerHTML = text;
     
        }

      } catch (error) {
        if (error.name === 'AbortError') {
          console.error("Fetch timed out: The server took too long to respond.");
        } else {
          console.error("Fetch failed:", error.message);
        }

      } finally {
        btnRefreshRunning = false;
        hideHourglass();
      }

    }

    function showHourglass() {
      document.body.style.cursor = 'wait';
    }

  // Function to change the cursor back to normal (default)
  function hideHourglass() {
    document.body.style.cursor = 'default';  // or 'auto' to let the browser determine the cursor based on context
  }

  function formatWithCommas(number) {
    if(number) {
      return number.replace(/\B(?=(\d{3})+(?!\d))/g, ",");
    }
    return "";
  }

  const hashCode = (str) => {
    let hash = 0;
    if(str) {
      for (let i = 0; i < str.length; i++) {
        hash = ((hash << 5) - hash) + str.charCodeAt(i);
        hash |= 0; 
      }
    }
    return hash;
  };
  
  // Kick off everything on initial page load
  registerUser();

  </script>

)rawliteral";

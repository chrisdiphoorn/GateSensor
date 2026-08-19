const char admin_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
	<html lang="en">
	<head>
		<meta charset="UTF-8">
		<meta name="mobile-web-app-capable" content="yes">
  	<meta name="theme-color" content="#1a5ca9">
		<meta name="msapplication-navbutton-color" content="#1a5ca9">
		<meta name="msapplication-starturl" content="/">
		<meta name="description" content="ESP32 Gate Sensor By C.Diphoorn 2026">
		<meta name="viewport" content="width=device-width, initial-scale=1">
  	<link rel="preload" fetchpriority="high" as="image" type="image/x-icon" href="/favicon.ico">   
		<title>GateSensor</title>
		<style>
		:root {
			--logs-header: #333;
		}
	
		h2 {
			font-size: 3.0rem;
			vertical-align: middle;
		}
	
		p {
			font-size: 3.0rem;
		}
	  
		body {
			font-family: 'Segoe UI', sans-serif;
			background: #f0f2f5;
			padding: 20px;
			padding-bottom: 25px;
    	margin:0px auto;
		}
	
		.log-container {
			display: flex;
			flex-direction: column;
			border: 1px solid #ccc;  		/* Optional: for visual definition of the container */
			border-radius: 4px;  		    /* Rounded just a little */
			width: auto;
			height: 300px;  	    	    /* Defines the total height of the viewport */
			overflow-y: auto;  		      /* Allows the entire container to scroll if needed, though sticky header handles most common case */
			overflow-x: hidden;
			position: relative;     		/* Needed for the sticky header to work correctly within this context */
		}
	
		.log-header {
			display: flex;
			font-family: Verdana, Geneva, sans-serif, monospace;
			font-size: 14px;
			font-weight: normal;
			color: white;
			background-color: var(--logs-header);
			width: 100%%;
			align-items: center;
			padding: 5px;
			justify-content: space-between;
			position: sticky;   		/* The key property: makes the header stick at the top of its parent container */
			top: 0;
			z-index: 10;         		/* Ensures the header sits above the log messages when scrolling */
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
			margin-top: auto;   		/* Pushes the footer to the bottom */
			vertical-align: middle;
			position: sticky;   		/* The key property: makes the header stick at the top of its parent container */
			bottom: 0;
			z-index: 10;       	  	/* Ensures the header sits above the log messages when scrolling */
			white-space: nowrap;
		}
	
		.footertime {
			display: flex;
			font-family: "Lucida Console", "Courier New", monospace;
			font-weight: normal;
			font-size: 12px;
			width: 100%%;
			padding-right: 15px;
			background-color: var(--logs-header);
			color: white;
			justify-content: flex-end;
		}

    .log-messages { padding: 10px; flex 1;}
    .log-messages p { margin: 0 0 5px 0; white-space: nowrap; font-size: 10px; font-family: "Lucida Console", "Courier New", monospace; white-space: pre; /* Forces HTML to keep all spaces */}
	
		.card {
			background: white;
			padding: 30px;
			border-radius: 8px;
			box-shadow: 0 8px 20px rgba(0, 0, 0, 0.15);
			width: auto;
			max-width: 1080px;
		}
	
		.switch-row {
			display: flex;
			justify-content: space-between;
			align-items: center;
			margin-bottom: 20px;
			padding: 10px;
			background: #e9ecef;
			border-radius: 8px;
		}
		.debug-row {
			display: flex;
			align-items: center;
			padding: 4px;
			background: #e9ecef;
			border-radius: 8px;
		}
		.debug {
			font-size: 12px; 
			position: relative;
			text-align: center;
		}

		.switch {
			position: relative;
			display: inline-block;
			width: 50px;
			height: 26px;
		}
	
	.switch input {
		opacity: 0;
		width: 0;
		height: 0;
	}
	
	.slider {
		position: absolute;
		cursor: pointer;
		top: 0;
		left: 0;
		right: 0;
		bottom: 0;
		background-color: #ccc;
		transition: .4s;
		border-radius: 34px;
    border: 1px solid #ccd1d1;
	}
	
	.slider:before {
		position: absolute;
		content: "";
		height: 18px;
		width: 18px;
		left: 4px;
		bottom: 4px;
		background-color: white;
		transition: .4s;
		border-radius: 50%%;
	}
	
	.flex-item {
		flex: 1;
		padding: 10px;
	}
	
	input:checked + .slider {
		background-color: #28a745;
	}
	
	input:checked + .slider:before {
		transform: translateX(24px);
	}
	
	.refresh-button {
		background-color: var(--logs-header);
		color: white;
		cursor: pointer;
		border: none;
		outline: inherit;
		margin-right: 20px;
	}
	
	.refresh-button:hover img {
		opacity: 0.7;
	}
	
	.container {
		max-width: 1080px;
		margin: auto;
		border: 1px solid #ccc;
		padding: 20px;
		border-radius: 10px;
	}
	
	.input-group {
		margin-bottom: 5px;
	}
	
	label {
		display: block;
		font-weight: 600;
		color: #34495e;
		margin-bottom: 5px;
		font-size: 0.9em;
	}
	
	input[type="text"],
	input[type="number"],
	input[type="password"],
	select {
		width: 100%%;
		max-width: 180px;
		padding: 10px;
		border: 1px solid #ccd1d1;
		border-radius: 6px;
		box-sizing: border-box;
		font-family: 'Courier New', monospace;
		font-size: 14px;
		transition: border 0.3s;
	}
	
	input:focus {
		border-color: #3498db;
		outline: none;
		box-shadow: 0 0 5px rgba(52, 152, 219, 0.3);
	}
	
	select:focus {
		border-color: #3498db;
		outline: none;
		box-shadow: 0 0 5px rgba(52, 152, 219, 0.3);
	}

	input:disabled {
		background-color: #f0f3f4;
		color: #95a5a6;
		cursor: not-allowed;
	}
	/* Fixed width classes (Alternative to W-25, W-50) */
	.w-100 {
		width: 100%% !important;
	}
	.w-75 {
		width: 75%% !important;
	}
	.w-50 {
		width: 50%% !important;
	}
	.w-25 {
		width: 25%% !important;
	}
	
	.tz {
		max-width: 280px !important;
	}
	
	.btn-save {
		width: auto;
		padding: 12px;
		background: #3498db;
		color: white;
		border: 1px solid #ccd1d1;
		border-radius: 6px;
		font-size: 16px;
		font-weight: bold;
		cursor: pointer;
		margin-top: 20px;
    margin-left: 10px;
		transition: background 0.3s;
	}
	
	.btn-save:hover {
		background: #2980b9;
	}
	
	.btn-sync {
		width: auto;
		padding: 12px;
		background: #ccc;
		height: 40px;
		color: white;
		border: 1px solid #ccd1d1;
		border-radius: 6px;
		font-size: 16px;
		font-weight: bold;
		cursor: pointer;
		margin-top: 30px;
    margin-left: 10px;
		transition: background 0.3s;
	}
	
	.btn-sync:hover {
		background: #adadad;
	}
	
	.field-container {
		display: flex;   	            /* Enables Flexbox */
		flex-wrap: wrap;              /* Allows wrapping to new lines */
		gap: 10px;    		            /* Sets 10px spacing between all items */
		justify-content: flex-start;  /* Align to the left */ 
	}
	
	.field-item {
		flex: 1;                      /* Grows, shrinks, and bases width on 5 columns */
		padding: 10px;
		box-sizing: border-box;       /* Ensures padding doesn't affect width */
		min-width: 180px;             /* Prevents fields from getting too narrow */
		flex-grow: 0;  	              /* Prevents items from auto aligning horizonally */
	}
		
  .field-item-long {
		flex: 1;                      /* Grows, shrinks, and bases width on 5 columns */
		padding: 10px;
		box-sizing: border-box;       /* Ensures padding doesn't affect width */
		min-width: 280px;             /* Prevents fields from getting too narrow */
		flex-grow: 0;  	              /* Prevents items from auto aligning horizonally */
	}
	.field-item-short {
		flex: 1;                      /* Grows, shrinks, and bases width on 5 columns */
		box-sizing: border-box;       /* Ensures padding doesn't affect width */
		align-items: center;
	}
	
	.field-pair {
  	display: flex;
  	align-items: stretch;
  	gap: 0px;
	}

	.field-item, .field-item-read {
  	padding: 10px 10px 10px 0;   /* the actual fix — equal vertical padding */
	}
	
	.field-item-read {
  	min-width: 80px;
	}

	.main-container {
		display: flex;
		justify-content: flex-start;
		flex-direction: column;
		margin: 39.84px;
	}
	.inline-slider {
    font-family: 'Segoe UI', sans-serif;
    font-size: 0.9em;
  }

	.header-item {
		padding 10px;
	}
	
	.header-container {
		font-family: Verdana, Geneva, sans-serif;
		font-size: 3.0rem;
		font-weight: bold;
		display: flex;
		align-items: center;
		gap: 10px;                /* Space between items */
	}
	
	.favicon-icon {
		width: 46px;
		height: 46px;
	}
	
	.version {
		font-size: 10px;
		padding-left: 46px;
		padding-bottom: 12px;
	}
	
	.test-container {
		width: 100%%;
		justify-content: flex-start;
		display: flex;
		align-items: center;
		gap: 10px;
		padding-bottom: 10px;
	}
	
	.testbutton {
		font-family: Verdana, Geneva, sans-serif;
		font-size: 10px;
		font-weight: bold;
		border-radius: 20px;
		background-color: #32CD32;       		/* purple #9370DB; */
		cursor: pointer;
		border: 1px solid black;
		padding-left: 8px;
		padding-right: 8px;
		padding-top: 2px;
		padding-bottom: 3px;
		color: white;
		box-shadow: 0 8px 10px rgba(0, 0, 0, 0.15);
	}
	
	.testbutton:hover {
		background: #CD32CD;
	}
	
	.dropdown-container {
		position: relative;
		display: inline-block;
		width: 250px;
	}
	
	.droparrow {
		width: 100%%;
		padding: 8px;
		padding-right: 30px;
		/* Space for the arrow */
		box-sizing: border-box;
	}
	
	.droparrow::-webkit-calendar-picker-indicator {
		display: block !important;
		opacity: 1 !important;
		position: absolute;
		right: 5px;
		cursor: pointer;
	}
  .obfuscated-input {
    outline: none;
    transition: all 0.3s ease;

    /* Obfuscation: make text transparent and add a blurry shadow */
    color: transparent;
    text-shadow: 0 0 8px rgba(0, 0, 0, 0.8);
  }

  /* Remove blur on hover or when clicked/focused */
  .obfuscated-input:hover,
  .obfuscated-input:focus {
    	color: #000;
    	text-shadow: none;
    	border-color: #007bff; /* Optional: highlight border on focus */
  }

	#loginPanel {
  	position: fixed;
  	top: 0; left: 0; right: 0; bottom: 0;
  	background: #8a8a86;
  	display: flex;
  	align-items: center;
  	justify-content: center;
  	z-index: 1000;
	}

.login-wrapper {
  width: 100%%;
  max-width: 600px;
  padding: 20px;
  text-align: center;
}

.login-input-group {
  display: flex;
  width: 100%%;
  max-width: 240px;        /* keeps the input rows from stretching edge-to-edge */
  margin: 0 auto 20px auto; /* auto left/right margins centers it within .login-wrapper */
  border-radius: 6px;
  overflow: hidden;
}

.login-icon {
  background: #e8e8e6;
  display: flex;
  align-items: center;
  justify-content: center;
  width: 60px;
  flex-shrink: 0;
  border-top-left-radius: 6px;
  border-bottom-left-radius: 6px;
  border-top-right-radius: 0;
  border-bottom-right-radius: 0;
}

.login-input-group input {
  flex: 1;
  border: none;
  padding: 16px 18px;
  font-size: 1.1rem;
  background: #fff;
  outline: none;
  border-top-left-radius: 0;
  border-bottom-left-radius: 0;
  border-top-right-radius: 6px;
  border-bottom-right-radius: 6px;
}

	.login-title {
  	color: #1a1a1a;
  	font-weight: 500;
  	margin-bottom: 40px;
  	font-size: 2.4rem;
	}

	.login-input-group input {
  	flex: 1;
	  border: none;
	  padding: 16px 18px;
	  font-size: 1.1rem;
	  background: #fff;
	  outline: none;
	}

.login-actions {
  display: flex;
  justify-content: center;   /* was space-between — center the button(s) instead */
  align-items: center;
  margin-top: 30px;
}

	.btn-forgot {
  	background: transparent;
  	border: 1px solid rgba(0,0,0,0.3);
	  color: #444;
	  padding: 12px 20px;
	  border-radius: 6px;
	  cursor: not-allowed;
	  font-size: 0.95rem;
	}

	.btn-signin {
		background: #3498db;
		color: white;
	  border: none;
	  padding: 14px 36px;
	  border-radius: 6px;
	  font-size: 1.1rem;
	  font-weight: bold;
	  cursor: pointer;
	}

	.btn-signin:hover {
  	background: #164d8f;
	}

	.login-footer {
  margin-top: 50px;
  color: rgba(0,0,0,0.5);
  font-size: 0.9rem;
	}

	#loginForm {
  	width: 100%%;
	}
	</style>
</head>

<body>

	<div id="loginPanel" style="display:none;">
  <div class="login-wrapper">
    <h1 class="login-title">Please sign in</h1>

    <form id="loginForm" onsubmit="event.preventDefault(); doLogin();">
      <div class="login-input-group">
        <div class="login-icon">
          <svg viewBox="0 0 24 24" width="20" height="20" fill="#000">
            <path d="M12 12c2.7 0 8 1.34 8 4v2H4v-2c0-2.66 5.3-4 8-4zm0-2a4 4 0 1 0 0-8 4 4 0 0 0 0 8z"/>
          </svg>
        </div>
        <input type="text" id="loginUser" placeholder="Username" autocomplete="username">
      </div>

      <div class="login-input-group">
        <div class="login-icon">
          <svg viewBox="0 0 24 24" width="20" height="20" fill="#000">
            <path d="M17 8V7a5 5 0 0 0-10 0v1H5v13h14V8h-2zm-8-1a3 3 0 0 1 6 0v1H9V7zm3 6a2 2 0 1 1 0 4 2 2 0 0 1 0-4z"/>
          </svg>
        </div>
        <input type="password" id="loginPass" placeholder="Password" autocomplete="current-password">
      </div>

      <div class="login-actions">
        <button type="submit" class="btn-signin">Sign in</button>
      </div>
    </form>

    <p id="loginError" style="color:#ffb3b3; text-align:center;"></p>

    <div class="login-footer">
      %HOSTNAME% %VERSION% &copy; 2026 &nbsp;&#127760;&nbsp; %CURRENTTIMEZONE%
    </div>
  </div>
	</div>


  <div id="adminPanel" style="display:none;">

    <main role="main">
		<div class="main-container">
			<div class="header-container"> <img src="/favicon.ico" alt="Icon" class="header-item favicon-icon" width="46" height="46">
				<div class="header-item">%HOSTNAME%</div>
			</div>
			<div class="version">%VERSION%</div>
		</div>
		<form class="card" action="/save" id="saveForm" method="POST">
			<h3>Network Info</h3>
			<div class="field-container">
				<div class="field-item input-group">
					<label for="adminusername">Username</label>
					<input type="text" id="adminusername" name="adminusername" value="%ADMINUSERNAME%" autocomplete="username" maxlength="31" required> </div>
				<div class="field-item input-group">
					<label for="adminpassword">Password</label>
					<input type="text" class="obfuscated-input" id="adminpassword" name="adminpassword" autocomplete="current-password" maxlength="31" value="%ADMINPASSWORD%"> </div>
			</div>
			<div class="field-container">
				<div class="field-item input-group">
					<label for="hostname">Hostname</label>
					<input type="text" id="hostname" name="hostname" maxlength="26" value="%HOSTNAME%"> </div>
				<div class="field-item input-group">
					<label for="ssid">SSID</label>
					<div class="dropdown-container">
						<input list="wifi-networks" type="text" name="ssid" id="ssid" value="%SSID%" class="droparrow" onClick="triggerScan()" autocomplete="off" maxlength="31">
						<datalist id="wifi-networks"></datalist>
					</div>
				</div>
				<div class="field-item input-group">
					<label for="password">WiFi Password</label>
					<input type="text" id="password" class="obfuscated-input" name="password" autocomplete="current-password" maxlength="63" value="%WIFIPASSWORD%"> </div>
			</div>
			<div class="switch-row"> <span style="font-weight: bold;">Use DHCP</span>
				<label for="dhcpToggle" class="switch">
					<input type="checkbox" name="dhcp" id="dhcpToggle" checked onchange="toggleStaticFields()"> <span class="slider"></span> </label>
			</div>
			<div id="static-fields">
				<div class="field-container">
					<div class="field-item input-group">
						<label for="ip">IP Address</label>
						<input type="text" id="ip" name="ip" class="static-input" inputmode="decimal" maxlength="16" value="%IP%">
          </div>
					<div class="field-item input-group">
						<label for="gateway">Gateway</label>
						<input type="text" id="gateway" name="gateway" class="static-input" inputmode="decimal" maxlength="16" value="%GATEWAY%">
          </div>
					<div class="field-item input-group">
						<label for="subnet">Subnet Mask</label>
						<input type="text" id="subnet" name="subnet" class="static-input" inputmode="decimal" maxlength="16" value="%SUBNET%">
          </div>
					<div class="field-item input-group">
						<label for="dns1">Primary DNS</label>
						<input type="text" id="dns1" name="dns1" class="static-input" inputmode="decimal" maxlength="16" value="%DNS1%">
          </div>
					<div class="field-item input-group">
						<label for="dns2">Secondary DNS</label>
						<input type="text" id="dns2" name="dns2" class="static-input" inputmode="decimal" maxlength="16" value="%DNS2%">
          </div>
				</div>
			</div>
			<div class="field-container">
				<div class="field-item input-group">
					<label for="ntpserver">NTP Server</label>
					<input type="text" id="ntpserver" name="ntpserver" maxlength="32" value="%NTPSERVER%">
        </div>
				<div class="field-item-long input-group">
					<label for="timezone">TimeZone</label>
					<select class="tz" id="timezone" name="timezone"></select>
        </div>
				<div style="display: flex; justify-content: flex-start; align-items: baseline;">
					<button id="syncbtn" type="button" class="input-group btn-sync" onclick="syncntp()">Sync NTP</button>
          <div style="display: flex; font-size: 12px; padding-left:10px;" id="devicefulltime"></div>
				</div>
			</div>
			<div class="field-container">
				<div class="field-item input-group">
					<label for="gatedisplay1">Display Device #1</label>
					<input type="text" id="gatedisplay1" name="gatedisplay1" maxlength="26" value="%GATEDISPLAY1%">
        </div>
				<div class="field-item input-group">
					<label for="gatedisplay2">Display Device #2</label>
					<input type="text" id="gatedisplay2" name="gatedisplay2" maxlength="26" value="%GATEDISPLAY2%">
        </div>
				<div class="field-item input-group">
					<label for="gatedisplay3">Display Device #3</label>
					<input type="text" id="gatedisplay3" name="gatedisplay3" maxlength="26" value="%GATEDISPLAY3%">
        </div>
				<div class="field-item input-group">
					<label for="gatedisplay4">Display Device #4</label>
					<input type="text" id="gatedisplay4" name="gatedisplay4" maxlength="26" value="%GATEDISPLAY4%">
        </div>
        <div class="field-item input-group">
					<label for="gatedisplay5">Display Device #5</label>
					<input type="text" id="gatedisplay5" name="gatedisplay5" maxlength="26" value="%GATEDISPLAY5%">
        </div>
        <div class="field-item input-group">
					<label for="gatedisplay6">Display Device #6</label>
					<input type="text" id="gatedisplay6" name="gatedisplay6" maxlength="26" value="%GATEDISPLAY6%">
        </div>
        <div class="field-item input-group">
					<label for="gatedisplay7">Display Device #7</label>
					<input type="text" id="gatedisplay7" name="gatedisplay7" maxlength="26" value="%GATEDISPLAY7%">
        </div>
        <div class="field-item input-group">
					<label for="gatedisplay8">Display Device #8</label>
					<input type="text" id="gatedisplay8" name="gatedisplay8" maxlength="26" value="%GATEDISPLAY8%">
        </div>
				<div class="field-item input-group">
					<label for="gatecamera">Camera Device</label>
					<input type="text" id="gatecamera" name="gatecamera" maxlength="26" value="%GATECAMERA%">
        </div>
				<div class="field-item input-group">
					<label for="gateled">LED Device</label>
					<input type="text" id="gateled" name="gateled" maxlength="26" value="%GATELED%">
        </div>
				<div class="field-item input-group">
					<label for="numpings">Ping Retries</label>
					<input type="text" id="numpings" name="numpings" class="w-50" maxlength="2" inputmode="decimal" value="%NUMPINGS%"> 
        </div>
			</div>
			<div class="field-container">
        <div class="field-item-long input-group">
          <label for="smartswitch">Smart Switch</label>
          <input type="checkbox" class="switch" name="smartswitch" id="smartswitch" %SMARTSWITCH%></input>
          <span style="font-size: 9px; position: relative; bottom: 10px;">2x Button press to change direction.</span>
        </div>
				<div class="field-item-long input-group">
          <label for="firewall">Firewall</label>
          <input type="checkbox" class="switch" name="firewall" id="firewall" %FIREWALL%></input>
					<span style="font-size: 9px; position: relative; bottom: 10px;">Block Suspect/Bad IP's</span>
        </div>
				<div class="field-item-long input-group">
          <label for="limiter">Limiter</label>
          <input type="checkbox" class="switch" name="limiter" id="limiter" %LIMITER%></input>
					<span style="font-size: 9px; position: relative; bottom: 10px;">Limit IP Connection Rate</span>
        </div>
      </div>
			<div class="field-container">
				<div class="field-pair">
					<div class="field-item input-group">
						<label for="alarmopensecs">Open Alarm (secs)</label>
						<input type="text" id="alarmopensecs" class="" inputmode="decimal" oninput="convertSecondsToMs('alarmopensecs', 'alarmopen')">
        	</div>
					<div class="field-item-read input-group">
						<label for="alarmopen">ms</label>
						<input readonly type="text" id="alarmopen" name="alarmopen" class="w-50" value="%ALARMOPEN%">
        	</div>
				</div>
				<div class="field-pair">
					<div class="field-item input-group">
						<label for="alarmclosesecs">Close Alarm (secs)</label>
						<input type="text" id="alarmclosesecs" class="" inputmode="decimal" oninput="convertSecondsToMs('alarmclosesecs', 'alarmclose')">
        	</div>
					<div class="field-item-read input-group">
						<label for="alarmclose">ms</label>
						<input readonly type="text" id="alarmclose" name="alarmclose" class="w-50" value="%ALARMCLOSE%">
        	</div>
				</div>
				<div class="field-pair">
					<div class="field-item input-group">
						<label for="alarmboxsecs">Box Alarm (secs)</label>
						<input type="text" id="alarmboxsecs" class="" inputmode="decimal" oninput="convertSecondsToMs('alarmboxsecs', 'alarmboxopen')">
        	</div>
        	<div class="field-item-read input-group">
						<label for="alarmboxopen">ms</label>
						<input readonly type="text" id="alarmboxopen" name="alarmboxopen" class="w-50" value="%ALARMBOXOPEN%">
        	</div>
				</div>
			</div>
			</br>
			<div class="debug-row"><span style="font-weight: bold;">Debug&nbsp;</span>
			<div class="field-container">
      	<div class="field-item-short input-group">
          <div class="debug">Requests&nbsp;</div><input type="checkbox" class="switch input-group" name="debugrequests" id="debugrequests" %DEBUGREQUESTS%></input> 
        </div>
				<div class="field-item-short input-group">
          <div class="debug">RequestParams&nbsp;</div><input type="checkbox" class="switch input-group" name="debugrequestparams" id="debugrequestparams" %DEBUGREQUESTPARAMS%></input> 
        </div>
				<div class="field-item-short input-group">
          <div class="debug">SentRequests&nbsp;</div><input type="checkbox" class="switch input-group" name="debugsent" id="debugsent" %DEBUGSENT%></input> 
        </div>
      	<div class="field-item-short input-group">
          <div class="debug">Memory&nbsp;</div><input type="checkbox" class="switch" name="debugmemory" id="debugmemory" %DEBUGMEMORY%></input>
        </div>
				<div class="field-item-short input-group">
          <div class="debug">System&nbsp;</div><input type="checkbox" class="switch" name="debugsystem" id="debugsystem" %DEBUGSYSTEM%></input>
        </div>
				<div class="field-item-short input-group">
          <div class="debug">LED&nbsp;</div><input type="checkbox" class="switch" name="debugled" id="debugled" %DEBUGLED%></input>
        </div>
				<div class="field-item-short input-group">
          <div class="debug">Tokens&nbsp;</div><input type="checkbox" class="switch" name="debugtokens" id="debugtokens" %DEBUGTOKENS%></input>
        </div>
				<div class="field-item-short input-group">
          <div class="debug">Queue&nbsp;</div><input type="checkbox" class="switch" name="debugqueue" id="debugqueue" %DEBUGQUEUE%></input>
        </div>
				<div class="field-item-short input-group">
          <div class="debug">Ping&nbsp;</div><input type="checkbox" class="switch" name="debugping" id="debugping" %DEBUGPING%></input>
        </div>
				<div class="field-item-short input-group">
          <div class="debug">mDNS&nbsp;</div><input type="checkbox" class="switch" name="debugmdns" id="debugmdns" %DEBUGMDNS%></input>
        </div>
					<div class="field-item-short input-group">
          <div class="debug">Gateway&nbsp;</div><input type="checkbox" class="switch" name="debuggateway" id="debuggateway" %DEBUGGATEWAY%></input>
        </div>
			</div>
			</div>
			<div style="display: flex; justify-content: flex-end;">
				<button type="submit" class="btn-save">Save Configuration</button>
			</div>
		</form>
		<br>
		<div class="switch-row">
			<div class="flex-item"> <span style="font-weight: bold; padding-top: 8px;">REBOOT</span>
				<label for="rebootme" class="switch">
					<input type="checkbox" id="rebootme" onchange="toggleCheckbox(this)"> <span class="slider"></span> </label>
			</div>
		</div>
		<div class="test-container">
      <span style="padding-bottom: 3px;">Display Devices&nbsp;</span>
			<button id="buttonopen" alt="test Device" class="testbutton" onclick="testdevice('Open')" aria-label="Open">Gate OPEN</button>
			<button id="buttonclosed" alt="test Device" class="testbutton" onclick="testdevice('Closed')" aria-label="Closed">Gate CLOSED</button>
			<button id="buttonopening" alt="test Device" class="testbutton" onclick="testdevice('Opening')" aria-label="Opening">Gate OPENING</button>
			<button id="buttonclosing" alt="test Device" class="testbutton" onclick="testdevice('Closing')" aria-label="Closing">Gate CLOSING</button>
			<button id="buttonlidopen" alt="test Device" class="testbutton" onclick="testdevice('LidOpen')" aria-label="LidOpen">Box OPEN</button>
			<button id="buttonlidclosed" alt="test Device" class="testbutton" onclick="testdevice('LidClosed')" aria-label="LidClosed">Box CLOSED</button>
			<button id="buttonboxalarmopen" alt="test Device" class="testbutton" onclick="testdevice('BoxAlarmOpen')" aria-label="BoxAlarmOpen">Box OPEN Alarm</button>
      <button id="buttongatealarmopen" alt="test Device" class="testbutton" onclick="testdevice('GateAlarmOpen')" aria-label="GateAlarmOpen">Gate OPEN Alarm</button>
      <button id="buttongatealarmclosed" alt="test Device" class="testbutton" onclick="testdevice('GateAlarmClosed')" aria-label="GateAlarmClosed">Gate CLOSED Alarm</button>
			<button id="buttonhelpalarm" alt="test Device" class="testbutton" onclick="testdevice('HelpAlarm')" aria-label="HelpAlarm">HELP Alarm</button>
      <button id="printDeviceTable" alt="test Device" class="testbutton" onclick="testdevice('printDeviceTable')" aria-label="printDeviceTable">Device Table</button>
      
      <span style="padding-bottom: 3px;">&nbsp;&nbsp;Gate Sensors&nbsp;</span>
      <button id="buttondeviceopen" alt="test Device" class="testbutton" onclick="testsensordevice('Open')" aria-label="Test Open">OPEN Triggered</button>
      <button id="buttondeviceclosed" alt="test Device" class="testbutton" onclick="testsensordevice('Closed')" aria-label="Test Closed">CLOSED Triggered</button>
		</div>
	</main>
	<div id="logcontainer" class="log-container">
		<div class="log-header"> <span>&nbsp;Log Messages</span>
			<button id="refreshBtn" alt="Refresh Logs" class="refresh-button" onclick="getLogs()" aria-label="Refresh">
				<svg fill="#ffffff" version="1.1" id="Capa_1" xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="18px" height="18px" viewBox="0 0 487.23 487.23" xml:space="preserve">
					<g>
						<g>
							<path d="M55.323,203.641c15.664,0,29.813-9.405,35.872-23.854c25.017-59.604,83.842-101.61,152.42-101.61
                        c37.797,0,72.449,12.955,100.23,34.442l-21.775,3.371c-7.438,1.153-13.224,7.054-14.232,14.512
                        c-1.01,7.454,3.008,14.686,9.867,17.768l119.746,53.872c5.249,2.357,11.33,1.904,16.168-1.205
                        c4.83-3.114,7.764-8.458,7.796-14.208l0.621-131.943c0.042-7.506-4.851-14.144-12.024-16.332
                        c-7.185-2.188-14.947,0.589-19.104,6.837l-16.505,24.805C370.398,26.778,310.1,0,243.615,0C142.806,0,56.133,61.562,19.167,149.06
                        c-5.134,12.128-3.84,26.015,3.429,36.987C29.865,197.023,42.152,203.641,55.323,203.641z" />
							<path d="M464.635,301.184c-7.27-10.977-19.558-17.594-32.728-17.594c-15.664,0-29.813,9.405-35.872,23.854
                        c-25.018,59.604-83.843,101.61-152.42,101.61c-37.798,0-72.45-12.955-100.232-34.442l21.776-3.369
                        c7.437-1.153,13.223-7.055,14.233-14.514c1.009-7.453-3.008-14.686-9.867-17.768L49.779,285.089
                        c-5.25-2.356-11.33-1.905-16.169,1.205c-4.829,3.114-7.764,8.458-7.795,14.207l-0.622,131.943
                        c-0.042,7.506,4.85,14.144,12.024,16.332c7.185,2.188,14.948-0.59,19.104-6.839l16.505-24.805
                        c44.004,43.32,104.303,70.098,170.788,70.098c100.811,0,187.481-61.561,224.446-149.059
                        C473.197,326.043,471.903,312.157,464.635,301.184z" /> </g>
					</g>
				</svg>
			</button>
		</div>
		<div id="logs" class="log-messages"></div>
		<div class="log-footer"> <span>HEAP Free:&nbsp;</span>
			<div id="freeheap"></div> <span>&nbsp;&nbsp;Blocks:&nbsp;</span>
			<div id="freeblock"></div>
			<div class="footertime" id="devicetime"></div>
		</div>
	</div>
	    <div style="text-align:right; padding:10px;">
      <button type="button" onclick="doLogout()">Logout</button>
    </div>

  </div>

</body>

</html>
<script>

  // Generate a quick random ID for this specific tab session
  let tabSessionId = Math.random().toString(36).substring(2, 15);
	
	let autoOffTimer;
	let btnRefreshRunning = false;

  let userRegistered = false;
  let lastHash;
  let isScanning = false;
  const siteHostname = window.location.origin;
  let lastScrollHeight = 0;

let userToken = localStorage.getItem('adminToken') || '';

async function checkSession() {
  if (!userToken) {
    showLoginForm();
    return;
  }
  try {
    const response = await fetch(siteHostname + '/timezones', { headers: { 'auth': userToken } });
    if (response.status === 401) {
      showLoginForm();
    } else {
      showAdminPanel();
    }
  } catch (err) {
    showLoginForm();
  }
}

function showLoginForm() {
  document.getElementById('loginPanel').style.display = 'flex';
  document.getElementById('adminPanel').style.display = 'none';
  document.getElementById('loginUser').focus();
}

function showAdminPanel() {
  document.getElementById('loginPanel').style.display = 'none';
  document.getElementById('adminPanel').style.display = 'block';
  loadTimezones();
  initEventStreams();

  const adminUserField = document.getElementById('adminusername');
  if (adminUserField) {
    adminUserField.focus();
  }
}

async function doLogin() {
  const username = document.getElementById('loginUser').value;
  const password = document.getElementById('loginPass').value;
  const errorEl = document.getElementById('loginError');
  errorEl.textContent = '';

  const body = new URLSearchParams({ username, password }).toString();

  try {
    const response = await fetch(siteHostname + '/login', {
      method: 'POST',
      headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
      body: body
    });

    if (!response.ok) {
      errorEl.textContent = 'Invalid username or password';
      return;
    }

    userToken = await response.text();
    localStorage.setItem('adminToken', userToken);
    showAdminPanel();

  } catch (err) {
    errorEl.textContent = 'Login failed — check connection';
  }
}

function doLogout() {
  localStorage.removeItem('adminToken');
  userToken = '';
  showLoginForm();
}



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
 
  window.onload = toggleStaticFields;
  
  const parser = new DOMParser();
  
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

  function toggleStaticFields() {
    const isDHCP = document.getElementById('dhcpToggle').checked;
    const staticInputs = document.querySelectorAll('.static-input');
    const container = document.getElementById('static-fields');
    staticInputs.forEach(input => {
      input.disabled = isDHCP;        // Disable inputs if DHCP is ON
    });
    container.style.opacity = isDHCP ? "0.5" : "1";
  }

  function toggleCheckbox(element) {
  	var xhr = new XMLHttpRequest();

  	if (element.checked) {
    	element.style.backgroundColor = '#ccc';
    	const logs = document.getElementById("logs");
    	while (logs.firstChild) {
      	logs.removeChild(logs.lastChild);
    	}
    	logs.innerHTML = "<b>Rebooting....</b>";

    	xhr.open("GET", siteHostname + "/reboot", true);
    	xhr.setRequestHeader('auth', userToken);

    	xhr.onreadystatechange = async function() {
      	if (this.readyState == 4) {
        	if (this.status === 401) {
	          logs.innerHTML = "<b>Session expired — please reload the page and try again.</b>";
        	}
	        // else: 200 means the device is rebooting, connection will naturally drop
      	}
    	};

    	xhr.send();
    	autoOffTimer = setTimeout(() => {
      	element.checked = false;
      	element.style.backgroundColor = '#2196F3';
    	}, 900);
  	}
	}
  
  if(!!window.EventSource) {
  
    var source = new EventSource(siteHostname +'/events');
    var logsource = new EventSource(siteHostname +'/logs');
    
    source.addEventListener('events', function(e) {
    
      let newHash = hashCode(e.data);
      if(lastHash != newHash) {
        var data = e.data.split('|');
        document.getElementById('freeheap').innerHTML = "<b>" + formatWithCommas(data[7]) + "</b> bytes";
        document.getElementById('freeblock').innerHTML = "<b>" + formatWithCommas(data[8]) + "</b> bytes";
        document.getElementById('devicetime').innerHTML = data[9];
        document.getElementById('devicefulltime').innerHTML = data[10];
        lastHash = newHash;
      }
    
    }, false);
  
    logsource.addEventListener('logs', function(e) {
      const logs = document.getElementById("logs");
      const data = e.data;
    
      if(logs) {
        const doc = parser.parseFromString(data, 'text/html');
        const paragraphs = doc.querySelectorAll('p');
        paragraphs.forEach((p, index) => {
          const newItem = document.createElement('p');
          newItem.textContent = p.textContent;
          logs.appendChild(newItem);
        });

      }

    }, false);
  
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

  const ssidinput = document.getElementById('ssid');
  
  ssidinput.addEventListener('focus', () => {
    ssidinput.value = ''; // Temporarily clear to show all
  });
  
  async function triggerScan() {

  if (isScanning) return;
  const input = document.getElementById('ssid');
  const list = document.getElementById('wifi-networks');
  if (list.options.length > 0) {
    input.value = '';
    if (input.showPicker) {
      input.showPicker();
    }
    return;
  }

  if (input.placeholder === "Scanning...") return;
  if (input.placeholder === "Scan Again.") {
    input.placeholder = "";
    return;
  }

  isScanning = true;
  input.placeholder = "Scanning...";
  input.blur();

  const maxAttempts = 8;       // ~8 tries
  const pollDelayMs = 1000;    // 1 second between tries

  try {
    let data = null;

    for (let attempt = 0; attempt < maxAttempts; attempt++) {
      const response = await fetch(siteHostname + '/ssidlist', {
        method: 'GET',
        headers: {
          'Content-Type': 'application/json;',
          'auth': userToken
        }
      });

      if (response.status === 202) {
        // Scan not ready yet — wait and retry
        await new Promise(resolve => setTimeout(resolve, pollDelayMs));
        continue;
      }

      if (!response.ok) {
        throw new Error(`HTTP ${response.status}`);
      }

      data = await response.json();
      break; // got real results, stop polling
    }

    if (data === null) {
      throw new Error("Scan timed out waiting for results");
    }

    const uniqueSSIDs = [...new Set(data)].filter(ssid => ssid.length > 0);
    list.innerHTML = "";
    uniqueSSIDs.forEach(ssid => {
      let option = document.createElement('option');
      option.value = ssid;
      list.appendChild(option);
    });

    input.placeholder = "Select..";
    isScanning = false;

    if (typeof input.showPicker === 'function') {
      input.showPicker();
    } else {
      input.focus();
    }

  } catch (err) {
    input.placeholder = "Scan Again.";
    isScanning = false;
  }
}

  function testdevice(optn) {
  	var xhr = new XMLHttpRequest();
  	const url = siteHostname + "/test?" + optn + "=" + optn;
  	xhr.open("GET", url, true);
  	xhr.setRequestHeader('auth', userToken);

  	xhr.onreadystatechange = function() {
    	if (this.readyState == 4) {
      	if (this.status === 401) {
        	console.error("Session expired — please reload the page and try again.");
      	} else if (this.status !== 200) {
        	console.error(`Test device request failed: HTTP ${this.status}`);
      	}
    	}
  	};

  	xhr.send();
	}

  function testsensordevice(optn) {
  	var xhr = new XMLHttpRequest();
  	const url = siteHostname + "/testsensor?" + optn + "=" + optn;
  	xhr.open("GET", url, true);
  	xhr.setRequestHeader('auth', userToken);

  	xhr.onreadystatechange = function() {
    	if (this.readyState == 4) {
      	if (this.status === 401) {
	        console.error("Session expired — please reload the page and try again.");
      	} else if (this.status !== 200) {
        	console.error(`Test sensor request failed: HTTP ${this.status}`);
      	}
    	}
  	};

  	xhr.send();
	}

	async function loadTimezones() {
  	const select = document.getElementById('timezone');
  	if (!select) return;

  	try {
    	const response = await fetch(siteHostname + '/timezones', {
      	headers: { 'auth': userToken }
    	});
    	if (!response.ok) throw new Error(`HTTP ${response.status}`);
    	const zones = await response.json();

    	select.innerHTML = '';
    	zones.forEach(zone => {
      	const option = document.createElement('option');
      	option.value = zone;
      	option.textContent = zone;
      	select.appendChild(option);
    	});

    	// Pre-select whatever the device currently has saved
    	select.value = "%CURRENTTIMEZONE%";

  	} catch (err) {
	    console.error('Failed to load timezone list:', err);
  	}
	}

  function syncntp() {
  	
		const server = document.getElementById("ntpserver");
		const tzSelect = document.getElementById('timezone');

	 	setTimeout(() => {
   		document.body.style.cursor = 'wait';
   		server.disabled = true;
  	}, 10);

	 	var xhr = new XMLHttpRequest();
		const url = siteHostname + '/sync?ntpserver=' + encodeURIComponent(server.value) + '&timezone=' + encodeURIComponent(tzSelect.value);
	 	xhr.open("GET", url, true);
	 	xhr.setRequestHeader('auth', userToken);

  	xhr.onreadystatechange = function() {
   		if (this.readyState == 4) {
      		setTimeout(() => {
        		server.disabled = false;
		        document.body.style.cursor = 'default';
	   		}, 10);
     		if (this.status === 401) {
		       console.error("Session expired — please reload the page and try again.");
     		} else if (this.status !== 200) {
       		console.error(`NTP sync failed: HTTP ${this.status}`);
	     	}
    	}
 		};	

  	xhr.send();
	}

  document.addEventListener('DOMContentLoaded', () => {
	  const form = document.getElementById('saveForm');

  	form.addEventListener('submit', async (event) => {
    	event.preventDefault();
    	const formData = new FormData(form);
    	const body = new URLSearchParams(formData).toString();

    	try {
      	const response = await fetch(siteHostname + '/save', {
        	method: 'POST',
        	headers: {
          	'Content-Type': 'application/x-www-form-urlencoded',
          	'auth': userToken
	        },
        	body: body
      	});

      	if (response.status === 401) {
        	console.error("Session expired — please reload the page and try again.");
	        return;
      	}

      	if (!response.ok) {
        	console.error(`Save failed: HTTP ${response.status}`);
	        return;
      	}

      	const result = await response.text();
      	// Optionally surface a success indication to the user here

    	} catch (error) {
      	console.error('Save request error:', error.message);
    	}
  	});
	});

  function formatWithCommas(number) {
    
    if(number) {
      return number.replace(/\B(?=(\d{3})+(?!\d))/g, ",");
    }
    return "";

  }

  const hashCode = (str) => {
    let hash = 0;
  
    if(str) {
      for(let i = 0; i < str.length; i++) {
        hash = ((hash << 5) - hash) + str.charCodeAt(i);
        hash |= 0;
      }
    }

    return hash;

  };

	function convertSecondsToMs(from, field) {
  	const secondsInput = document.getElementById(from);
  	const msInput = document.getElementById(field);
  
  	if (secondsInput && msInput) {
    	const seconds = parseFloat(secondsInput.value);
    
    	if (!isNaN(seconds)) {
      	msInput.value = Math.round(seconds * 1000);
    	} else {
      	msInput.value = ""; // Clears the field if input is invalid or empty
    	}
  	}
	}
	
	window.addEventListener("DOMContentLoaded", () => {
  	const msInputao = document.getElementById("alarmopen");
  	const secondsInputao = document.getElementById("alarmopensecs");

  	if (msInputao && secondsInputao) {
    	const ms = parseFloat(msInputao.value);

    	if (!isNaN(ms)) {
      	secondsInputao.value = ms / 1000;
    	}
  	}

		const msInputac = document.getElementById("alarmclose");
  	const secondsInputac = document.getElementById("alarmclosesecs");

  	if (msInputac && secondsInputac) {
    	const ms = parseFloat(msInputac.value);

    	if (!isNaN(ms)) {
      	secondsInputac.value = ms / 1000;
    	}
  	}
		
		const msInputba = document.getElementById("alarmboxopen");
  	const secondsInputba = document.getElementById("alarmboxsecs");

  	if (msInputba && secondsInputba) {
    	const ms = parseFloat(msInputba.value);

    	if (!isNaN(ms)) {
      	secondsInputba.value = ms / 1000;
    	}
  	}

	});

	checkSession();

</script>
)rawliteral";
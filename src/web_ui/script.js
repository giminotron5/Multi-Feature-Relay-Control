// ============================================================
// Relay Controller - Desktop Mock ESP
// ============================================================
//
// Change this number to preview another relay count.
// The real Arduino value comes from RELAY_COUNT.
//
// ============================================================
const n = 4;

// Mock ESP internal state.
// This represents relayState[] on the Arduino.
let mockRelayState = Array(n).fill(0);

// ------------------------------------------------------------
// Mock version of the ESP API
// ------------------------------------------------------------
// The Arduino exposes:
//
// GET /api/state
// GET /relay?ch=X&state=0|1
// GET /all?state=0|1
//
// Here we simulate those endpoints locally.
// ------------------------------------------------------------
const MockESP = {
  async state() { return [...mockRelayState]; },

  async relay(channel, state) {
    const index   = Number(channel) - 1;

    if(index >= 0 && index < n)
    {
      mockRelayState[index] = Number(state) ? 1 : 0;
      return "OK";
    }

    throw new Error("Invalid relay channel");
  },

  async all(state) {
    mockRelayState.fill(Number(state) ? 1 : 0);
    return "OK";
  }
};

// ------------------------------------------------------------
// UI
// ------------------------------------------------------------
function draw(s)
{
  const g       = document.getElementById("grid");
  const summary = document.getElementById("summary");

  g.innerHTML = "";

  let activeCount = 0;

  for(let i = 0; i < n; i++)
  {
    const on = s[i] === 1;

    if(on) activeCount++;

    const d     = document.createElement("div");
    d.className = "relay" + (on ? " active" : "");

    d.innerHTML = "<h2>Relay " + (i + 1) + "</h2>" +
                  '<div class="state">' + (on ? "ON" : "OFF") + "</div>" +
                  '<button class="' + (on ? "off" : "on") + '" onclick="setRelay(' + i + "," + (on ? 0 : 1) + ')">' + (on ? "TURN OFF" : "TURN ON") + "</button>";

    g.appendChild(d);
  }

  summary.textContent = activeCount + " / " + n + " ON";
}

// ------------------------------------------------------------
// Same logical functions as the original page
// ------------------------------------------------------------
async function refresh()
{
  try
  {
    const state = await MockESP.state();
    draw(state);
  }
  catch(e)
  {
    document.getElementById("connection").textContent = "Mock ESP: error";
    console.error(e);
  }
}

async function setRelay(i, s)
{
  try
  {
    await MockESP.relay(i + 1, s);
  }
  catch(e)
  {
    console.error(e);
  }

  refresh();
}

async function setAll(s)
{
  try
  {
    await MockESP.all(s);
  }
  catch(e)
  {
    console.error(e);
  }

  refresh();
}

// Initial state + periodic refresh,
// just like the real ESP page.
refresh();
setInterval(refresh, 1000);

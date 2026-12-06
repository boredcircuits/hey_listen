// Utility to fetch from a URL
const fetch = (url) => {
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    xhr.open('GET', url, true);
    xhr.timeout = 15000; // 15 second timeout

    xhr.onload = () => {
      const response = {
        ok: xhr.status >= 200 && xhr.status < 300,
        status: xhr.status,
        statusText: xhr.statusText,
        json: () => {
          try {
            return Promise.resolve(JSON.parse(xhr.responseText));
          } catch (e) {
            return Promise.reject(new Error("Failed to parse response JSON"));
          }
        },
        text: () => Promise.resolve(xhr.responseText)
      };
      resolve(response);
    };

    xhr.onerror = () => reject(new Error('Network request failed'));
    xhr.ontimeout = () => reject(new Error('Network request timed out'));

    xhr.send();
  });
};

// Get the weather from Open Meteo
const fetchWeather = (pos) => {
  const now = new Date();
  let max = -Infinity;
  let min = Infinity;
  let sequence = Promise.resolve();
  
  // Fetch the forecast and current temperature
  sequence = sequence
    .then(() => fetch(
      'https://api.open-meteo.com/v1/forecast?' +
      'latitude=' + pos.coords.latitude +
      '&longitude=' + pos.coords.longitude +
      '&daily=sunrise,sunset' +
      '&timezone=auto' +
      '&forecast_days=1' +
      '&timeformat=unixtime'))
    .then(res => res.ok ? res.json() : null)
    .then(data => {
      if ( data && data.daily ) {
        const msg = {
          'SUNRISE': data.daily.sunrise[0],
          'SUNSET': data.daily.sunset[0],
        };
        Pebble.sendAppMessage(msg);
      }
    })
    .catch(() => console.log("Unexpected failure processing weather:", err));
}

// Get weather data
const getWeather = (event) => {
//   let pos = {coords: {latitude: 40.5853, longitude: -105.0844}};
//   fetchWeather(pos);
  navigator.geolocation.getCurrentPosition(
    fetchWeather,
    err => console.error(`Location error: ${err.message}`),
    { timeout: 15000, maximumAge: 60000 }
  );
};

Pebble.addEventListener('ready', getWeather);
Pebble.addEventListener('appmessage', getWeather);
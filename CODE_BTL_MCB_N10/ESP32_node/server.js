
const express = require("express");
const mysql = require("mysql2");

const app = express();

app.use(express.json());
app.use(express.static("public"));

/* ==========================
   MYSQL CONNECTION
========================== */

const db = mysql.createConnection({
  host: "127.0.0.1",
  user: "root",
  password: "304123",
  database: "iot_farm_db"
});

db.connect((err) => {
  if (err) {
    console.error("MySQL Error:", err);
    return;
  }

  console.log("MySQL Connected");
});

/* ==========================
   RAM DATA
========================== */

let latestData = {
  node1: null,
  node2: null,
  control: {
    mode: "auto",
    fan: 0,
    light: 0,
    time: "--"
  }
};

let desiredControl = {
  mode: "auto",
  fan: 0,
  light: 0
};

let pendingControl = null;
let pendingUntil = 0;

const PENDING_LOCK_MS = 12000;

/* ==========================
   FUNCTIONS
========================== */

function normalizeBool(v) {
  return (
    v === true ||
    v === 1 ||
    v === "1" ||
    v === "true"
  );
}

function applyIncomingSensor(incoming) {
  const now = Date.now();

  if (
    incoming.source_node === 1 ||
    incoming.node_id === 1
  ) {
    latestData.node1 = incoming;
  }

  if (
    incoming.source_node === 2 ||
    incoming.node_id === 2
  ) {
    latestData.node2 = incoming;
  }

  const hasControlState =
    incoming.mode !== undefined ||
    incoming.fan !== undefined ||
    incoming.light !== undefined;

  if (!hasControlState) return;

  if (pendingControl && now < pendingUntil) {

    if (pendingControl.mode === "auto") {

      latestData.control = {
        ...latestData.control,
        ...incoming,
        mode: "auto",
        time:
          incoming.time ||
          "Đang chờ Node 0 phản hồi..."
      };

      if (
        String(incoming.mode) === "auto"
      ) {
        pendingControl = null;
        pendingUntil = 0;

        latestData.control = {
          mode: "auto",
          fan: Number(incoming.fan || 0),
          light: Number(incoming.light || 0),
          time: incoming.time || "--"
        };

        console.log(
          "AUTO ACK from Node 0 matched."
        );
      }

      return;
    }

    latestData.control = {
      mode: pendingControl.mode,
      fan: pendingControl.fan,
      light: pendingControl.light,
      time:
        incoming.time ||
        "Đang chờ Node 0 phản hồi..."
    };

    const matched =
      Number(incoming.fan) ===
        Number(pendingControl.fan) &&
      Number(incoming.light) ===
        Number(pendingControl.light) &&
      String(incoming.mode) ===
        String(pendingControl.mode);

    if (matched) {
      pendingControl = null;
      pendingUntil = 0;

      latestData.control = {
        mode: incoming.mode,
        fan: Number(incoming.fan || 0),
        light: Number(incoming.light || 0),
        time: incoming.time || "--"
      };

      console.log(
        "MANUAL ACK from Node 0 matched."
      );
    }

    return;
  }

  latestData.control = {
    mode:
      incoming.mode ||
      latestData.control.mode ||
      "auto",

    fan: Number(incoming.fan || 0),
    light: Number(incoming.light || 0),
    time: incoming.time || "--"
  };
}

/* ==========================
   SENSOR DATA
========================== */

app.post("/api/sensor", (req, res) => {

  const incoming = req.body;

  console.log("SENSOR:", incoming);

  applyIncomingSensor(incoming);

  const sql =
  `
  INSERT INTO sensor_data
  (
      gateway,
      source_node,
      temp,
      hum,
      soil_raw,
      soil_percent,
      rain_raw,
      rain_percent,
      lux,
      msg_serial,
      fan,
      light,
      mode,
      created_at
  )
  VALUES
  (
      ?,?,?,?,?,?,?,?,?,?,?,?,?,
      NOW()
  )
  `;

  db.query(
    sql,
    [
      incoming.gateway || "node_0",
      incoming.source_node ||
      incoming.node_id,

      incoming.temp,
      incoming.hum,

      incoming.soil_raw,
      incoming.soil_percent,

      incoming.rain_raw,
      incoming.rain_percent,

      incoming.lux,

      incoming.msg_serial,

      incoming.fan || 0,
      incoming.light || 0,

      incoming.mode || "auto"
    ],
    (err, result) => {

      if (err) {
        console.log(
          "MYSQL INSERT ERROR"
        );
        console.log(err);
      } else {
        console.log(
          "MYSQL SAVED"
        );
      }

      res.json({
        ok: true,
        latestData
      });
    }
  );

});

/* ==========================
   DASHBOARD DATA
========================== */

app.get("/api/latest", (req, res) => {
  res.json(latestData);
});

/* ==========================
   SQL QUERY NODE1
========================== */

app.get("/api/sql/node1", (req, res) => {

  db.query(
    `
    SELECT *
    FROM sensor_data
    WHERE source_node = 1
    ORDER BY id DESC
    LIMIT 1
    `,
    (err, result) => {

      if (err) {
        return res
          .status(500)
          .json(err);
      }

      res.json(result[0] || {});
    }
  );

});

/* ==========================
   SQL QUERY NODE2
========================== */

app.get("/api/sql/node2", (req, res) => {

  db.query(
    `
    SELECT *
    FROM sensor_data
    WHERE source_node = 2
    ORDER BY id DESC
    LIMIT 1
    `,
    (err, result) => {

      if (err) {
        return res
          .status(500)
          .json(err);
      }

      res.json(result[0] || {});
    }
  );

});

/* ==========================
   CONTROL
========================== */

app.get("/api/control", (req, res) => {
  res.json(desiredControl);
});

app.post("/api/control", (req, res) => {

  const mode =
    req.body.mode || "manual";

  const payload = {
    mode,
    fan: normalizeBool(req.body.fan)
      ? 1
      : 0,

    light: normalizeBool(
      req.body.light
    )
      ? 1
      : 0
  };

  desiredControl = payload;

  if (payload.mode === "auto") {

    pendingControl = {
      mode: "auto",
      fan: null,
      light: null
    };

    latestData.control = {
      ...latestData.control,
      mode: "auto",
      time:
        "Đang chờ Node 0 phản hồi..."
    };

  } else {

    pendingControl = payload;

    latestData.control = {
      mode: payload.mode,
      fan: payload.fan,
      light: payload.light,
      time:
        "Đang chờ Node 0 phản hồi..."
    };
  }

  pendingUntil =
    Date.now() +
    PENDING_LOCK_MS;

  console.log(
    "CONTROL:",
    payload
  );

  res.json({
    ok: true,
    payload,
    latestData
  });

});

/* ==========================
   HOME
========================== */

app.get("/", (req, res) => {
  res.sendFile(
    __dirname +
      "/public/index.html"
  );
});

/* ==========================
   START SERVER
========================== */

app.listen(
  3000,
  "0.0.0.0",
  () => {
    console.log(
      "Web running: http://localhost:3000"
    );
  }
);


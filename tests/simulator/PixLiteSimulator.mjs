import http from "node:http";


// Two local controllers with deliberately synthetic health and file data.
const macs = {"127.0.0.1": "0200DAA10001", "127.0.0.2": "0200DAA10002"};
const nodes = new Map();
let requests = 0;

function log(event) {
  console.log(JSON.stringify({at:new Date().toISOString(), ...event}));
}

function handle(req, res) {
  const ip = req.socket.localAddress;
  const state = nodes.get(ip);
  const colorType = process.env.PIXLITE_SIM_COLOUR || (ip.endsWith(".2") ? "RGBWX" : "RGB");
  const high = colorType === "RGBWX";
  const colorRes = high ? "16Bit" : "8Bit";
  const pal = colorType === "RGB" ? [] : [
    [255,0,0,31,201], [0,0,0,255,0], [0,0,0,0,255], [0,64,255,12,52],
  ].filter((_,i) => i !== 2 || high).map(row => row.slice(0,colorType.length).map(n => high ? n*257 : n));
  const reply = (status, body) => {
    res.writeHead(status, {"Content-Type": "application/json", Connection:"close"});
    res.end(JSON.stringify(body));
  };
  if (req.method === "GET" && req.url === "/ver") {
    log({ip, req:"version"});
    reply(200, {resp:"version", result:{prodFamily:1349089331, oem:0, fwVer:"4.0.0",
      apiVer:[{maj:"v1",min:[0,10]}], operUser:{en:true,authReqd:false}}});
    return;
  }
  if (req.method === "GET" && req.url === "/__snapshot") {
    reply(200, {ip, ...state});
    return;
  }
  if (req.method === "POST" && req.url === "/__fail-next") {
    state.failNext = true;
    reply(200, {ok:true});
    return;
  }
  if (req.method !== "POST" || req.url !== "/v1.10/?user=oper") {
    reply(404, {error:"Unexpected path or method"});
    return;
  }
  let json = "";
  req.setEncoding("utf8");
  req.on("data", data => { json += data; if (json.length > 8192) req.destroy(); });
  req.on("end", () => {
    try {
      const message = JSON.parse(json);
      const response = {resp:message.req, id:message.id};
      const params = message.params;
      const number = ++requests;
      log({number, ip, req:message.req, params: ["modePlayback", "progInt"].includes(message.req) ? params : undefined});
      if (message.req === "constantRead") response.result = {constant:{dev:{macAddr:macs[ip]}}};
      else if (message.req === "statusRead") response.result = {status:{status:"Normal",mode:state.file || state.color ? "playback" : "live",
        params:{op:state.file ? "File" : state.color ? "Color" : undefined}}};
      else if (message.req === "configRead") response.result = {config:{pix:{colorType},operIf:{colorRes,pal}}};
      else if (message.req === "statisticRead") response.result = {statistic:{dev:{temp:{current:22.5},cpu:3,bankVolt:[5012]}}};
      else if (message.req === "fileList") response.result = {files:[{file:"Intro.scn",attr:"v"},{file:"Chorus.pl",attr:"v"},{file:"Hidden.scn",attr:"h"}]};
      else if (message.req === "modePlayback" || message.req === "progInt") {
        if (state.failNext) {
          state.failNext = false;
          log({number,ip,outcome:"injected HTTP 503"});
          reply(503, {});
          return;
        }
        if (message.req === "modePlayback") {
          if (params.op === "Color") {
            if (Object.keys(params).length !== 5 || params.colorRes !== colorRes ||
                params.durMs !== 0 || params.fadeMs !== 0 || !Array.isArray(params.color) ||
                params.color.length !== colorType.length || !params.color.every(x => Number.isInteger(x) && x >= 0 && x <= (high ? 65535 : 255)))
              throw new Error("Invalid block colour");
            state.color = params.color;
            state.colourWrites++;
            state.file = "";
          } else {
            if (params.op !== "File" || !["Intro.scn", "Chorus.pl"].includes(params.file) || ![0,1].includes(params.cnt) || ![0,100,250,500,1000,2000,5000].includes(params.fadeMs))
              throw new Error("Invalid playback parameters");
            state.file = params.file;
            state.color = null;
            state.cues++;
          }
          response.result = {status:{mode:"playback"}};
        } else {
          const item = params.item?.[0];
          if (params.item.length !== 1 || item.out !== "Pix" || item.op !== "Set" || item.durMs !== 50 ||
              !Number.isInteger(item.fc) || item.fc < 0 || item.fc > 255)
            throw new Error("Invalid intensity parameters");
          state.level = item.fc;
          state.levelWrites++;
        }
        log({number,ip,outcome:"accepted",file:state.file,color:state.color,level:state.level});
      } else throw new Error("Unknown request");
      reply(200,response);
    } catch (error) {
      log({ip,outcome:"invalid",message:error.message});
      reply(400,{error:"Invalid fixture request"});
    }
  });
}

for (const ip of Object.keys(macs)) {
  nodes.set(ip,{file:"",cues:0,color:null,colourWrites:0,level:255,levelWrites:0,failNext:false});
  const server = http.createServer(handle);
  server.on("error", error => { console.error(error.message); process.exit(1); });
  server.listen(80,ip,()=>console.error(`Simulator listening on ${ip}:80`));
}

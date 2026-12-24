import http from "node:http";
const PORT = Number(process.env.PORT || 8787);
const API_KEY = process.env.OPENAI_API_KEY;
const MODEL = process.env.OPENAI_MODEL || "gpt-5-mini";
const schema = {
  type:"object", additionalProperties:false,
  properties:{
    reply:{type:"string"},
    objects:{type:"array",maxItems:350,items:{
      type:"object",additionalProperties:false,
      properties:{
        id:{type:"integer",minimum:1,maximum:20000},
        x:{type:"number",minimum:-100000,maximum:100000},
        y:{type:"number",minimum:-100000,maximum:100000},
        scale:{type:"number",minimum:0.1,maximum:5},
        rotation:{type:"number",minimum:-3600,maximum:3600}
      },
      required:["id","x","y","scale","rotation"]
    }}
  },
  required:["reply","objects"]
};
function send(res,status,body){
  res.writeHead(status,{"Content-Type":"text/plain; charset=utf-8","Access-Control-Allow-Origin":"*","Access-Control-Allow-Methods":"POST, OPTIONS","Access-Control-Allow-Headers":"Content-Type"});
  res.end(body);
}
http.createServer(async(req,res)=>{
  if(req.method==="OPTIONS") return send(res,204,"");
  if(req.url!=="/chat"||req.method!=="POST") return send(res,404,"Not found");
  if(!API_KEY) return send(res,503,"Server missing OPENAI_API_KEY");
  try{
    let raw="";
    for await(const chunk of req){raw+=chunk;if(raw.length>12000)return send(res,413,"Request too large");}
    const prompt=String(JSON.parse(raw).prompt||"").trim().slice(0,3000);
    if(!prompt)return send(res,400,"Prompt is required");
    const ai=await fetch("https://api.openai.com/v1/responses",{
      method:"POST",
      headers:{"Authorization":`Bearer ${API_KEY}`,"Content-Type":"application/json"},
      body:JSON.stringify({
        model:MODEL,
        instructions:[
          "You are GD AI Assistant, a Geometry Dash 2.2 editor layout planner.",
          "Convert the user's request into a playable compact layout plan.",
          "Return only the JSON schema. Coordinates are editor coordinates; begin near x=300,y=150.",
          "Use object ID 1 for solid square blocks and ID 8 for standard spikes; use simple objects only.",
          "Use no more than 120 objects for ordinary requests and never exceed 350.",
          "Leave clear gaps and vary spacing by requested difficulty.",
          "This prototype creates a fresh layout each time; it cannot edit previous layouts yet.",
          "Do not claim objects were placed; the player must press Apply in the game."
        ].join(" "),
        input:prompt,
        text:{format:{type:"json_schema",name:"gd_layout",strict:true,schema}}
      })
    });
    const result=await ai.json();
    if(!ai.ok)return send(res,502,result?.error?.message||`AI request failed: ${ai.status}`);
    const output=(result.output||[]).flatMap(x=>x.content||[]).find(x=>x.type==="output_text")?.text;
    if(!output)return send(res,502,"AI returned no layout");
    const plan=JSON.parse(output);
    const lines=[`REPLY|${String(plan.reply||"Layout plan ready").replace(/[\\r\\n|]/g," ")}`];
    for(const o of (plan.objects||[]).slice(0,350)){
      const id=Math.max(1,Math.min(20000,Math.trunc(Number(o.id)||1)));
      const x=Math.max(-100000,Math.min(100000,Number(o.x)||0));
      const y=Math.max(-100000,Math.min(100000,Number(o.y)||0));
      const scale=Math.max(.1,Math.min(5,Number(o.scale)||1));
      const rotation=Math.max(-3600,Math.min(3600,Number(o.rotation)||0));
      lines.push(`OBJECT|${id}|${x}|${y}|${scale}|${rotation}`);
    }
    send(res,200,lines.join("\n"));
  }catch(e){send(res,500,String(e?.message||"Unexpected server error"));}
}).listen(PORT,()=>console.log(`GD AI Assistant server listening on :${PORT}`));

/*

- McElroyKB.hpp — Mechro x McElroy Knowledge Base
- =================================================
- 100 structured problems across 5 categories.
- Zero external dependencies — pure C++17 standard library.
-
- Each Problem has:
- - code : unique ID (e.g. "H01")
- - category : Heater | Hydraulics | Facer | DataLogger | General
- - keywords : vector of match tokens (lowercase)
- - symptom : what the technician observes
- - probable_cause : most likely root cause
- - solution : recommended repair action
- - parts : recommended part numbers
- - machine : TracStar | PitBull | Acrobat | All
- - phase : Heating | Cooling | Facing | Fusion | Setup | Any
- - severity : 1 (monitor) -> 5 (shutdown immediately)
- - safety_flag : true = lead response with safety warning
- - safety_note : safety warning text
*/

#pragma once
#include <string>
#include <vector>
#include <map>

struct Problem {
std::string code;
std::string category;
std::vector<std::string> keywords;
std::string symptom;
std::string probable_cause;
std::string solution;
std::string parts;
std::string machine;
std::string phase;
int severity; // 1–5
bool safety_flag;
std::string safety_note;
};

// ─── Urgency helper ────────────────────────────────────────────
inline std::string urgency_label(int sev) {
if (sev >= 5) return "Immediate";
if (sev >= 3) return "Soon";
return "Monitor";
}

// ─── Knowledge Base ────────────────────────────────────────────
inline std::vector<Problem> build_kb() {
return {

// ══════════════════════════════════════════
// HEATER H01–H25
// ══════════════════════════════════════════
{"H01","Heater",{"heater","not heating","cold","no heat","temperature","reaching"},
"Heater plate not reaching set temperature",
"Blown fuse, failed SSR, or broken heating element",
"Check main fuse continuity; test SSR with multimeter; measure element resistance — replace if open circuit.",
"RLY-SSR Solid State Relay, FUS-MAIN Fuse Kit","All","Heating",5,true,
"SAFETY: Heater plate surface may still be hot even when not heating. Allow to cool and verify with pyrometer before touching."},

{"H02","Heater",{"heater","uneven","hot spot","cold spot","pyrometer"},
"Uneven heat distribution across heater plate",
"Coating contamination, damaged element zone, or plate warping",
"Clean plate with lint-free non-synthetic cloth. Verify with calibrated pyrometer across 5 zones. Replace plate if delta >10°F.",
"HTR-PLT Heater Plate, HTR-COAT Heater Coating","All","Heating",4,true,
"SAFETY: Never use synthetic cloth — fibers bond to plate and contaminate pipe face."},

{"H03","Heater",{"heater","overheat","too hot","exceeding"},
"Heater plate temperature exceeding setpoint",
"SSR stuck in closed (on) position or RTD reading low",
"Power off immediately. Test SSR — replace if stuck closed. Verify RTD resistance matches spec.",
"RLY-SSR Solid State Relay, SNS-RTD RTD Sensor","All","Heating",5,true,
"SAFETY: Overheated plate can scorch pipe and cause fire risk. Shut down and allow to cool before inspection."},

{"H04","Heater",{"rtd","sensor","error","open circuit"},
"RTD sensor error code or open circuit fault",
"RTD wire break, connector corrosion, or sensor element failure",
"Test RTD continuity at connector. Replace sensor if open. Check extension cord connector for corrosion.",
"SNS-RTD RTD Sensor, CRD-ACR Heater Cord","All","Heating",4,false,""},

{"H05","Heater",{"rtd","reading","wrong","inaccurate","offset"},
"RTD temperature reading does not match pyrometer measurement",
"RTD calibration drift or incorrect RTD type installed",
"Verify RTD type (PT100 vs PT1000). Calibrate against NIST-traceable pyrometer. Replace if drift >5°F.",
"SNS-RTD RTD Sensor","All","Heating",3,false,""},

{"H06","Heater",{"heater","slow","recovery","thermal lag"},
"Heater plate taking too long to recover between fusions",
"Wind exposure, low voltage supply, or undersized generator",
"Shield machine from wind. Verify generator output voltage under load. Check supply cable gauge.",
"","All","Heating",3,false,""},

{"H07","Heater",{"heater","coating","worn","sticking","pipe sticks"},
"Pipe material sticking to heater plate",
"PTFE non-stick coating worn through",
"Replace heater plate coating or full plate. Never scrape coating — metal contamination ruins joint.",
"HTR-COAT Heater Coating, HTR-PLT Heater Plate","All","Heating",4,true,
"SAFETY: Do not use metal tools on heater plate surface. Scratches create contamination points."},

{"H08","Heater",{"heater","plate","scratched","gouged","damaged"},
"Physical scratches or gouges on heater plate surface",
"Tool contact or transport damage",
"Minor scratches: re-coat if available. Deep gouges: replace plate immediately — voids will form at damage site.",
"HTR-PLT Heater Plate","All","Heating",4,false,""},

{"H09","Heater",{"heater","cord","acrobat","extension","continuity"},
"Acrobat heater extension cord continuity fault",
"Internal wire break from repeated flexing or crush damage",
"Test cord continuity pin-to-pin. Replace cord before next use — do not tape and continue.",
"CRD-ACR Acrobat Heater Cord","Acrobat","Heating",5,true,
"SAFETY: Damaged heater cord is an electrical shock and fire hazard. Take out of service immediately."},

{"H10","Heater",{"heater","insertion","time","short","insufficient"},
"Heater insertion time below specification minimum",
"Operator rushed transition or timer not monitored",
"Do not proceed with fusion. Allow pipe to cool fully, re-face, and repeat heating with correct timed insertion.",
"","All","Heating",5,false,""},

{"H11","Heater",{"melt","ring","incomplete","partial","cold spot"},
"Incomplete melt ring on pipe face after heating",
"Heater plate contact gap, contamination, or cold zone on plate",
"Inspect plate flatness and contact. Check for contamination. Verify insertion pressure per procedure.",
"HTR-PLT Heater Plate","All","Heating",5,true,
"SAFETY: Fusing with incomplete melt creates a defective joint that will fail under pressure."},

{"H12","Heater",{"heater","insertion","pressure","too high"},
"Heater insertion pressure exceeding specification",
"Operator using fusion pressure during heating phase instead of facing pressure",
"Reduce carriage pressure to facing/drag pressure only during heater insertion. Review McElroy University procedure.",
"","All","Heating",3,false,""},

{"H13","Heater",{"heater","removal","slow","changeover","transition"},
"Heater-to-fusion transition time exceeding maximum",
"Operator slow on heater removal, environmental obstruction",
"Practice changeover drill. Clear path for heater removal before cycle begins. Target <10 seconds for most sizes.",
"","All","Transition",3,false,""},

{"H14","Heater",{"heater","storage","case","transport","damage"},
"Heater storage case damaged — heater integrity unknown",
"Transport drop or crush",
"Inspect heater plate for warping, cracks, and connector damage before use. Verify pyrometer reading across full plate.",
"HTR-PLT Heater Plate","All","Setup",3,true,
"SAFETY: Do not use a heater with unknown transport damage. Verify flat plate and correct RTD reading first."},

{"H15","Heater",{"voltage","low","generator","power","supply"},
"Generator or power supply voltage below heater minimum",
"Undersized generator, long cable run, or overloaded circuit",
"Measure supply voltage at heater connection under load. Must meet McElroy minimum spec. Use heavier gauge cable or larger generator.",
"","All","Heating",3,false,""},

{"H16","Heater",{"pyrometer","mismatch","display","actual"},
"Machine display temperature does not match manual pyrometer reading",
"RTD calibration drift or pyrometer emissivity setting incorrect",
"Set pyrometer emissivity to 0.95 for heater plate. Calibrate RTD. Trust pyrometer as ground truth.",
"SNS-RTD RTD Sensor","All","Heating",3,false,""},

{"H17","Heater",{"heater","fuse","blown","no power"},
"Heater fuse blown — no power to heater circuit",
"Short circuit, overload, or SSR failure causing fuse to open",
"Identify cause of overcurrent before replacing fuse. Check SSR and wiring harness for fault.",
"FUS-MAIN Fuse Kit, RLY-SSR Solid State Relay","All","Heating",4,true,
"SAFETY: Never replace fuse without identifying root cause — fuse protects against fire."},

{"H18","Heater",{"heater","connector","pin","bent","damaged"},
"Heater power connector pin bent or damaged",
"Physical damage from misaligned connection",
"Do not force connector. Straighten or replace pin. Verify polarity before reconnecting.",
"CON-KIT Connector Service Kit","All","Heating",4,true,
"SAFETY: Misaligned high-current connector can arc and cause fire. Inspect before every connection."},

{"H19","Heater",{"thermal","blanket","insulation","missing"},
"Thermal blanket or heater insulation missing or damaged",
"Lost in field or damaged during transport",
"Heater without insulation loses heat to ambient rapidly. Replace blanket. Critical in cold weather.",
"INS-HTR Heater Insulation Blanket","All","Heating",2,false,""},

{"H20","Heater",{"ambient","cold","weather","below freezing"},
"Ambient temperature below freezing affecting fusion parameters",
"Cold environment causing pipe to chill rapidly after heater removal",
"Extend heater soak time per McElroy cold-weather procedure. Use wind barriers. Pre-warm pipe ends if necessary.",
"","All","Heating",3,false,""},

{"H21","Heater",{"heater","plate","warped","not flat"},
"Heater plate not sitting flat against pipe face",
"Plate warped from thermal shock or drop",
"Check plate flatness with straight edge. Replace if warped — uneven contact creates voids.",
"HTR-PLT Heater Plate","All","Heating",5,true,
"SAFETY: A warped heater plate will produce an unreliable joint that may fail in service."},

{"H22","Heater",{"heater","time","exceeded","overcooked"},
"Pipe over-heated — heater in contact too long",
"Operator distraction or timer failure",
"Remove heater immediately. Allow pipe to cool completely. Re-face and restart from beginning.",
"","All","Heating",4,false,""},

{"H23","Heater",{"heater","element","resistance","out of spec"},
"Heating element resistance measurement out of specification",
"Element degradation from thermal cycling",
"Test element resistance with calibrated ohmmeter. Replace heater plate if out of spec range.",
"HTR-PLT Heater Plate","All","Heating",4,false,""},

{"H24","Heater",{"heater","smoke","burning","smell"},
"Smoke or burning smell from heater assembly",
"Contaminant on plate, wiring insulation breakdown, or SSR failure",
"Immediately power off and remove from service. Identify source before any restart.",
"","All","Heating",5,true,
"SAFETY: Smoke indicates potential fire hazard. Do not restart until source is confirmed safe."},

{"H25","Heater",{"heater","pe","material","contamination","oil","grease"},
"Heater plate contaminated with oil, grease, or pipe coating",
"Field contamination from nearby equipment or pipe exterior",
"Clean heater plate with isopropyl alcohol and lint-free cloth. Verify clean with white cloth wipe test.",
"","All","Heating",4,true,
"SAFETY: Contaminated heater plate will produce a defective joint. Clean before every fusion cycle."},

// ══════════════════════════════════════════
// HYDRAULICS Y01–Y25
// ══════════════════════════════════════════
{"Y01","Hydraulics",{"carriage","sluggish","slow","movement"},
"Carriage moves sluggishly or with high resistance",
"Low hydraulic fluid, cold ambient temp, or guide rod friction",
"Check sight gauge — fill to HIGH mark. Warm up system 5 min in cold weather. Lubricate guide rods.",
"HYD-FLUID Hydraulic Oil, LUB-KIT Lube Kit","TracStar","Any",3,false,""},

{"Y02","Hydraulics",{"pressure","drop","cooling","hold"},
"Hydraulic pressure dropping during cooling hold phase",
"Cylinder seal wear (CYL-4401 degradation) allowing bypass",
"Measure pressure decay rate. If >10% per minute, rebuild cylinder with HYD-4401 seal kit.",
"HYD-4401 Seal Kit","TracStar","Cooling",5,true,
"SAFETY: Relieve all hydraulic pressure before opening any hydraulic circuit."},

{"Y03","Hydraulics",{"hydraulic","fluid","low","sight gauge"},
"Hydraulic fluid level below minimum on sight gauge",
"Leak or maintenance interval missed",
"Fill to HIGH mark with approved fluid. Inspect all fittings and hoses for leak source.",
"HYD-FLUID Hydraulic Oil","All","Any",3,false,""},

{"Y04","Hydraulics",{"hydraulic","fluid","leak","dripping"},
"Visible hydraulic fluid leak",
"Fitting loose, hose worn, or cylinder rod seal failed",
"Identify leak source. Tighten fitting or replace hose/seal. Clean spill — hydraulic fluid is a slip hazard.",
"SL-KIT Seal Kit, HSE-HYD Hose Set","All","Any",4,true,
"SAFETY: Hydraulic fluid under pressure can penetrate skin. Never use bare hand to find a leak."},

{"Y05","Hydraulics",{"hydraulic","hose","burst","ruptured"},
"Hydraulic hose rupture — fluid spraying",
"Hose age, abrasion damage, or pressure spike beyond hose rating",
"Emergency shutdown immediately. Do not restart until hose is replaced. Inspect adjacent hoses.",
"HSE-HYD Hydraulic Hose Set","All","Any",5,true,
"SAFETY: High-pressure fluid injection injury is a medical emergency. Seek immediate medical attention if skin contact."},

{"Y06","Hydraulics",{"pump","noise","cavitation","whining"},
"Hydraulic pump producing abnormal noise or whine",
"Cavitation from low fluid level or pump inlet restriction",
"Check fluid level immediately. Inspect inlet filter. If noise persists after fill, pump may need replacement.",
"PMP-HYD Hydraulic Pump","All","Any",4,true,
"SAFETY: Continued operation with pump cavitation causes rapid pump failure and potential system damage."},

{"Y07","Hydraulics",{"prv","relief valve","pressure","not building"},
"System pressure not building to setpoint — PRV suspect",
"PRV set too low, stuck open, or contaminated seat",
"Verify PRV setting per service manual. Clean or replace PRV if contaminated.",
"PRV-2200 Relief Valve","All","Any",4,false,""},

{"Y08","Hydraulics",{"drag","pressure","high","calibration"},
"Drag pressure reading higher than expected before calibration",
"Guide rod friction, pipe misalignment, or carriage binding",
"Run drag calibration per DataLogger procedure. Check guide rod lubrication. Verify pipe is level in clamps.",
"LUB-KIT Lube Kit","All","Setup",3,false,""},

{"Y09","Hydraulics",{"drag","calibration","fail","out of range"},
"Drag pressure calibration failing — out of acceptable range",
"Excessive mechanical resistance in carriage, or transducer fault",
"Lubricate guide rods and re-attempt calibration. If still failing, inspect transducer and carriage rollers.",
"TRN-1000 Pressure Transducer, LUB-KIT Lube Kit","All","Setup",3,false,""},

{"Y10","Hydraulics",{"cylinder","drift","leaking","seals"},
"Hydraulic cylinder drifting under load — position not holding",
"Internal cylinder seal bypass",
"Perform cylinder bypass test per service manual. If drift >1 inch/minute, rebuild cylinder.",
"CYL-REB Cylinder Rebuild Kit","All","Any",4,true,
"SAFETY: Cylinder drift during fusion will produce an out-of-spec joint. Do not fuse until repaired."},

{"Y11","Hydraulics",{"solenoid","valve","stuck","not shifting"},
"Solenoid valve not shifting — carriage not responding",
"Solenoid coil failure or contaminated valve spool",
"Test coil resistance. Clean or replace DCV. Check for 12V signal at coil connector.",
"SOL-DCV Directional Control Valve","All","Any",4,false,""},

{"Y12","Hydraulics",{"hydraulic","filter","clogged","indicator"},
"Hydraulic filter restriction indicator active",
"Filter element loaded past service interval",
"Replace filter element immediately. Check fluid for contamination — may need full system flush.",
"FLT-HYD Hydraulic Filter","All","Any",3,false,""},

{"Y13","Hydraulics",{"hydraulic","fluid","contaminated","milky","water"},
"Hydraulic fluid appears milky or discolored — water contamination",
"Condensation, rain ingress, or failed reservoir seal",
"Drain and flush hydraulic system completely. Replace filter. Refill with fresh approved fluid.",
"HYD-FLUID Hydraulic Oil, FLT-HYD Filter","All","Any",4,false,""},

{"Y14","Hydraulics",{"pressure","spike","sudden","surge"},
"Sudden hydraulic pressure spike detected by DataLogger",
"Water hammer, solenoid fault, or blocked return line",
"Check for blocked return line. Inspect solenoid valve for proper timing. Review DataLogger pressure trace.",
"SOL-DCV Directional Control Valve","All","Any",4,true,
"SAFETY: Pressure spikes can rupture hoses. Inspect hose condition after any spike event."},

{"Y15","Hydraulics",{"transducer","pressure","wrong","reading"},
"Pressure transducer reading incorrect — DataLogger mismatch",
"Transducer calibration drift or wiring fault",
"Zero-cal transducer per DataLogger procedure. Check wiring harness connector at transducer. Replace if drift persists.",
"TRN-1000 Pressure Transducer","All","Any",3,false,""},

{"Y16","Hydraulics",{"pitbull","pressure","low","fusion"},
"PitBull machine not reaching fusion pressure specification",
"PitBull-specific hydraulic circuit issue or insert size mismatch",
"Verify pipe OD against PitBull insert chart. Check PB hydraulic circuit PRV setting.",
"HYD-PB PitBull Seal Kit, INS-PB PitBull Insert Set","PitBull","Fusion",5,false,""},

{"Y17","Hydraulics",{"oil","temperature","hot","overheating"},
"Hydraulic oil temperature warning",
"Extended operation in high ambient temp, low fluid level, or clogged cooler",
"Allow system to cool. Check fluid level. Clean hydraulic cooler if present. Reduce duty cycle.",
"HYD-FLUID Hydraulic Oil","All","Any",4,true,
"SAFETY: Overheated hydraulic oil is a fire risk. Do not operate until temperature returns to normal range."},

{"Y18","Hydraulics",{"carriage","ram","full extension","bottomed out"},
"Carriage ram at full extension before proper pipe engagement",
"Pipe cut lengths too short, or incorrect setup for pipe size",
"Re-measure pipe cut lengths per McElroy setup chart for machine and pipe size.",
"","All","Setup",3,false,""},

{"Y19","Hydraulics",{"pump","not","starting","prime"},
"Hydraulic pump not priming or building pressure at startup",
"Air in pump inlet, low fluid, or pump coupling failure",
"Fill reservoir to HIGH mark. Prime pump per startup procedure. Check pump coupling condition.",
"PMP-HYD Hydraulic Pump","All","Setup",4,false,""},

{"Y20","Hydraulics",{"jaw","clamp","slipping","pipe slip"},
"Pipe slipping in jaw clamps during fusion cycle",
"Wrong insert size, contaminated inserts, or insufficient clamp pressure",
"Verify insert size matches pipe OD exactly. Clean insert surfaces. Check clamp hydraulic pressure.",
"INS-KIT Jaw Insert Kit","All","Any",5,true,
"SAFETY: Pipe slip during fusion creates a critically defective joint and is a safety hazard."},

{"Y21","Hydraulics",{"insert","wrong size","mismatch"},
"Wrong jaw insert size installed for current pipe OD",
"Setup error — incorrect insert selected from kit",
"Remove pipe and verify OD with calipers. Select correct insert from McElroy insert size chart.",
"INS-KIT Jaw Insert Kit","All","Setup",4,false,""},

{"Y22","Hydraulics",{"guide","rod","scored","scratched"},
"Guide rod surface scoring or wear observed",
"Abrasive dirt contamination or insufficient lubrication",
"Clean guide rods thoroughly. Apply McElroy approved lubricant. Check for high drag after lubrication.",
"LUB-KIT Lube Kit, GBR-TS Guide Bar Set","TracStar","Any",3,false,""},

{"Y23","Hydraulics",{"clamp","stuck","release","wont open"},
"Jaw clamp not releasing after fusion cycle",
"Hydraulic pressure trapped in clamp circuit, or mechanical latch fault",
"Verify clamp release valve is actuated. Check for hydraulic pressure lock. Inspect clamp pawl mechanism.",
"","All","Post-Fusion",3,false,""},

{"Y24","Hydraulics",{"tracstar","battery","dead","low voltage"},
"TracStar battery voltage low — controls unresponsive",
"Battery discharged or battery age",
"Charge battery minimum 8 hours. If capacity below 80%, replace battery pack.",
"BAT-TS TracStar Battery","TracStar","Any",4,false,""},

{"Y25","Hydraulics",{"hydraulic","system","flush","contamination"},
"Hydraulic system requires full flush after major contamination event",
"Water ingress, metal contamination, or wrong fluid type added",
"Drain entire system. Flush with clean approved fluid. Replace all filters. Refill and cycle 10 minutes before use.",
"HYD-FLUID Hydraulic Oil, FLT-HYD Filter","All","Any",4,false,""},

// ══════════════════════════════════════════
// FACER F01–F25
// ══════════════════════════════════════════
{"F01","Facer",{"facer","stall","motor","stops"},
"Facer stalls during shaving cycle",
"Dull blades, low hydraulic pressure to facer motor, or pipe not fully clamped",
"Inspect and rotate blades. Verify hydraulic pressure to facer circuit. Confirm pipe is fully clamped.",
"BLD-TRM Trimmer Blades","All","Facing",3,false,""},

{"F02","Facer",{"blade","dull","rough face","chitchat"},
"Rough or chattering pipe face after facing",
"Dull trimmer blades causing chatter marks on pipe face",
"Rotate blades to unused edge. If all edges dull, replace blade set before fusion.",
"BLD-TRM Trimmer Blades","All","Facing",4,false,""},

{"F03","Facer",{"facer","incomplete","shave","ribbon","not continuous"},
"Facer not producing continuous ribbon — incomplete face",
"Facer bottoming out, insufficient cut depth, or pipe misaligned",
"Adjust facer depth setting. Verify pipe ends are in same horizontal plane in clamps.",
"","All","Facing",4,false,""},

{"F04","Facer",{"facer","chips","contamination","face","debris"},
"PE chips or debris remaining on pipe face after facing",
"Facer not clearing chips, or chip deflector damaged",
"Clean pipe face with lint-free cloth before heater insertion. Never blow with compressed air — static contamination.",
"","All","Facing",4,true,
"SAFETY: Any contamination on pipe face will cause a defective joint."},

{"F05","Facer",{"facer","alignment","offset","pipe","ends"},
"Pipe ends not coplanar after facing — one end higher than other",
"Clamp insert size mismatch or pipe OD variance between two pipes",
"Verify both pipes have identical OD. Check insert sizing. Re-face after correcting clamp setup.",
"INS-KIT Jaw Insert Kit","All","Facing",4,false,""},

{"F06","Facer",{"facer","hydraulic","motor","slow"},
"Facer hydraulic motor running slowly",
"Low pressure to facer circuit or flow control restriction",
"Verify facer circuit pressure. Check flow control valve setting. Inspect motor for wear.",
"","All","Facing",3,false,""},

{"F07","Facer",{"facer","blade","holder","loose","vibration"},
"Facer blade holder loose — excessive vibration during facing",
"Mounting bolt loose or blade holder wear",
"Torque blade holder bolts to spec. Inspect holder for wear — replace if worn.",
"BLD-HLDR Blade Holder Kit","All","Facing",3,false,""},

{"F08","Facer",{"facing","gap","between","pipe ends","not flush"},
"Gap visible between pipe ends after facing — not perfectly flat",
"Facer blades worn unevenly or facer head not perpendicular to pipe axis",
"Replace blades. Check facer head alignment. Verify pipe in clamps is not canted.",
"BLD-TRM Trimmer Blades","All","Facing",4,false,""},

{"F09","Facer",{"facer","locked","wont engage","insert"},
"Facer not engaging between pipe ends — locked out",
"Facer safety interlock engaged or carriage not in correct position",
"Verify carriage is at correct facing gap position. Check facer safety interlock mechanism.",
"","All","Facing",3,false,""},

{"F10","Facer",{"facer","pipe","ovality","out of round"},
"Pipe OD ovality preventing clean facing",
"Pipe deformed during storage or transport",
"Use pipe re-rounder tool to restore round shape before clamping and facing.",
"RND-KIT Pipe Re-Rounder","All","Setup",3,false,""},

{"F11","Facer",{"facing","ribbon","thick","uneven"},
"Facing ribbon uneven thickness across width",
"Pipe not level in clamps, or facer head pivot wear",
"Recheck pipe levelness in both jaws. Inspect facer pivot bearings for play.",
"","All","Facing",3,false,""},

{"F12","Facer",{"facer","drive","belt","broken","slipping"},
"Facer drive belt broken or slipping",
"Belt wear or mis-tension",
"Replace drive belt per facer service manual. Set tension to spec.",
"BLT-FCR Facer Drive Belt","All","Facing",4,false,""},

{"F13","Facer",{"facer","noise","grinding","bearing"},
"Grinding noise from facer during operation",
"Facer bearing wear or debris in blade assembly",
"Inspect facer bearings. Clear any debris from blade assembly. Replace worn bearings.",
"BRG-FCR Facer Bearing Kit","All","Facing",4,false,""},

{"F14","Facer",{"facing","pipe","contamination","oil","grease"},
"Pipe face contaminated with oil or grease after facing",
"Hydraulic fluid or lubricant on facer blades",
"Clean blades with IPA. Clean pipe face before proceeding. Trace and fix contamination source.",
"","All","Facing",5,true,
"SAFETY: Oil-contaminated pipe face will create a defective joint. Never proceed without clean face."},

{"F15","Facer",{"facer","not removing","material","hard pipe"},
"Facer struggling to remove material from harder pipe",
"Incorrect blade type for pipe material, or low facer speed",
"Verify blade specification for pipe material/SDR rating. Check facer drive speed.",
"BLD-TRM Trimmer Blades","All","Facing",3,false,""},

{"F16","Facer",{"facer","removed","too much","over shaved"},
"Facer removing excessive material — pipe wall too thin at face",
"Facer depth set too deep or multiple facing cycles",
"Measure remaining pipe wall. If below minimum, cut back pipe and re-face at correct depth.",
"","All","Facing",4,false,""},

{"F17","Facer",{"facer","angular","pipe","not square"},
"Faced pipe end not square to pipe axis",
"Pipe deflecting in clamp during facing or facer head misalignment",
"Ensure pipe is fully supported and not deflecting. Check facer head perpendicularity.",
"","All","Facing",4,false,""},

{"F18","Facer",{"pe","shavings","static","cling"},
"PE shavings clinging to pipe face via static",
"Dry conditions generating static electricity",
"Use antistatic brush to remove shavings. Do not blow with air. Wipe with IPA.",
"","All","Facing",3,false,""},

{"F19","Facer",{"blade","count","wrong","setup"},
"Wrong number of blades installed in facer head",
"Setup error — blades missing or incorrect configuration",
"Verify blade count and configuration per McElroy facer spec for machine model.",
"BLD-TRM Trimmer Blades","All","Setup",3,false,""},

{"F20","Facer",{"facer","storage","blades","edge","damaged"},
"Facer blade edges damaged in storage",
"Improper storage allowing blade contact",
"Inspect all blade edges. Replace any with chipped or rolled edges. Store in blade case.",
"BLD-TRM Trimmer Blades","All","Setup",3,false,""},

{"F21","Facer",{"facing","time","too long","slow cycle"},
"Facing cycle taking excessively long to complete",
"Very dull blades, high pipe hardness, or low facer motor speed",
"Replace blades. Check facer hydraulic circuit pressure. Measure cycle time against McElroy spec.",
"BLD-TRM Trimmer Blades","All","Facing",2,false,""},

{"F22","Facer",{"facer","insert","gap","too wide"},
"Gap between facer and pipe faces too wide — facer not reaching",
"Carriage position incorrect or wrong facer size for pipe",
"Adjust carriage position per McElroy facing gap specification. Verify facer model matches machine.",
"","All","Facing",3,false,""},

{"F23","Facer",{"facer","motor","reverse","wrong direction"},
"Facer motor running in reverse direction",
"Motor wiring reversed during service or phase reversal",
"Reverse motor lead connections per wiring diagram. Verify direction before engaging pipe.",
"","All","Facing",4,false,""},

{"F24","Facer",{"facer","retract","wont","stuck in"},
"Facer not retracting after facing cycle",
"Hydraulic retract circuit fault or mechanical bind",
"Check hydraulic pressure to retract port. Inspect facer pivot and retract mechanism for bind.",
"","All","Facing",3,false,""},

{"F25","Facer",{"facing","pressure","excessive","pipe","deform"},
"Excessive facing pressure deforming thin-wall pipe",
"Facer advance pressure too high for pipe SDR rating",
"Reduce facer advance hydraulic pressure. Use lower pressure spec for thin-wall SDR pipe.",
"","All","Facing",4,true,
"SAFETY: Deformed pipe ends cannot be properly fused. Inspect wall thickness before proceeding."},

// ══════════════════════════════════════════
// DATALOGGER L01–L15
// ══════════════════════════════════════════
{"L01","DataLogger",{"datalogger","bluetooth","connection","fail","wont connect"},
"DataLogger Bluetooth connection failure",
"Tablet RAM memory loss, Bluetooth stack fault, or COM port mismatch",
"Reboot tablet fully. Re-pair Bluetooth. Verify COM port in DataLogger DL3 menu matches tablet assignment.",
"FW-DL DataLogger Firmware","All","Any",2,false,""},

{"L02","DataLogger",{"datalogger","pressure","reading","wrong","inaccurate"},
"DataLogger showing incorrect pressure values",
"Transducer calibration drift or damaged transducer cable",
"Run zero-cal procedure. Inspect transducer cable for damage. Replace transducer if drift persists after calibration.",
"TRN-1000 Pressure Transducer","All","Any",3,false,""},

{"L03","DataLogger",{"datalogger","memory","full","storage"},
"DataLogger storage full — cannot record new joints",
"Archive backlog not cleared",
"Archive all completed joint reports to McElroy Vault cloud. Clear device storage after verified backup.",
"","All","Any",2,false,""},

{"L04","DataLogger",{"datalogger","firmware","update","outdated"},
"DataLogger firmware update available or required",
"Outdated firmware causing compatibility issues",
"Update firmware via McElroy Connect app before starting job. Verify version in device settings.",
"FW-DL DataLogger Firmware","All","Any",1,false,""},

{"L05","DataLogger",{"joint","report","failed","parameter","out of range"},
"Joint report flagging failed fusion parameters",
"One or more fusion parameters exceeded spec limits",
"Do not move pipe. Record joint number and failure parameter. Notify QC supervisor for disposition decision.",
"","All","Post-Fusion",5,true,
"SAFETY: A flagged joint must be evaluated by QC before the pipeline is pressurized."},

{"L06","DataLogger",{"vault","sync","fail","upload","cloud"},
"Joint reports failing to sync to McElroy Vault",
"No cellular/WiFi signal, expired Vault subscription, or app token expired",
"Verify network connectivity. Re-authenticate Vault account. Sync when signal available — data is stored locally.",
"","All","Any",1,false,""},

{"L07","DataLogger",{"fusion","aborted","open time","close time","exceeded"},
"Fusion cycle aborted — open or close time exceeded",
"Operator too slow on heater removal, or carriage mechanical issue causing slow closure",
"Review DataLogger time stamp for each phase. Practice transition if operator speed issue. Inspect carriage if mechanical.",
"","All","Fusion",4,false,""},

{"L08","DataLogger",{"datalogger","battery","dead","low"},
"DataLogger tablet battery dead or critically low",
"Tablet not charged overnight",
"Charge tablet minimum 4 hours. Carry USB power bank on job site. Do not start fusion without charged DataLogger.",
"BAT-DL DataLogger Battery","All","Any",3,false,""},

{"L09","DataLogger",{"datalogger","app","crash","freeze"},
"DataLogger app crashing or freezing during fusion",
"Software bug, low tablet memory, or incompatible OS version",
"Close background apps. Restart DataLogger app. Update app if update available. Contact McElroy support if persists.",
"","All","Any",3,false,""},

{"L10","DataLogger",{"transducer","cable","damaged","kinked"},
"Pressure transducer cable damaged or kinked",
"Physical damage from carriage pinch or field abuse",
"Replace transducer cable. Route replacement cable away from moving carriage components.",
"TRN-1000 Pressure Transducer","All","Any",3,false,""},

{"L11","DataLogger",{"datalogger","time","clock","wrong","date"},
"DataLogger showing incorrect date or time on joint reports",
"RTC battery dead or timezone not set",
"Set correct date, time, and timezone in DataLogger settings. Replace RTC coin cell if setting won't hold.",
"","All","Any",1,false,""},

{"L12","DataLogger",{"datalogger","operator","id","required"},
"DataLogger requiring operator ID before allowing fusion",
"Operator credential not entered or expired",
"Enter valid operator ID. Verify McElroy University certification is current for operator.",
"","All","Setup",1,false,""},

{"L13","DataLogger",{"joint","number","duplicate","already used"},
"Duplicate joint number error in DataLogger",
"Job file not incremented correctly or joint number manually re-entered",
"Check joint number sequence. Advance to next unused number. Do not reuse joint numbers.",
"","All","Any",2,false,""},

{"L14","DataLogger",{"datalogger","heater","not logged","joint report","logging"},
"Heater temperature not being logged in joint report",
"RTD not connected to DataLogger or sensor fault",
"Verify RTD sensor connection to DataLogger. Check sensor reading in live data screen.",
"SNS-RTD RTD Sensor","All","Any",3,false,""},

{"L15","DataLogger",{"datalogger","report","export","pdf","print"},
"Unable to export or print joint reports from DataLogger",
"Printer not paired or PDF export format error",
"Verify Bluetooth printer pairing. Use Vault cloud export as alternative. Update DataLogger app.",
"","All","Any",1,false,""},

// ══════════════════════════════════════════
// GENERAL G01–G10
// ══════════════════════════════════════════
{"G01","General",{"pipe","contamination","dirt","mud","face"},
"Pipe face or bore contaminated with field debris",
"Site contamination — mud, dirt, water, or debris",
"Wipe pipe face with IPA and lint-free cloth. Install end caps on pipe bore immediately after cutting.",
"","All","Setup",5,true,
"SAFETY: Any contamination on fusion face creates a structurally defective joint."},

{"G02","General",{"pipe","ovality","deformed","out of round"},
"Pipe ovality preventing proper clamping or facing",
"Pipe deformed during storage, shipping, or bending",
"Re-round pipe with McElroy pipe re-rounder tool. Measure OD after re-rounding before inserting in machine.",
"RND-KIT Pipe Re-Rounder","All","Setup",3,false,""},

{"G03","General",{"alignment","angular","lateral","pipe","misaligned"},
"Pipe ends misaligned — angular or lateral offset visible",
"Pipe not supported or clamped straight",
"Support pipe with appropriate rollers/stands. Verify co-linear alignment in both planes before fusion.",
"","All","Setup",4,true,
"SAFETY: Fusing misaligned pipe will produce a joint that cannot meet pressure test requirements."},

{"G04","General",{"weather","rain","moisture","wet"},
"Rain or moisture exposure risk during fusion",
"Unprotected field conditions",
"Erect weather shield over fusion zone. Never fuse with visible moisture on pipe face or heater plate.",
"","All","Any",4,true,
"SAFETY: Moisture in the fusion zone creates steam voids and a defective joint."},

{"G05","General",{"pm","maintenance","service","overdue","hours"},
"Preventive maintenance interval exceeded",
"Maintenance schedule not followed",
"Schedule PM service with certified technician. Document in machine service record.",
"PM-KIT Full PM Service Kit","All","Any",3,false,""},

{"G06","General",{"machine","transport","drop","damage"},
"Machine suspected of transport damage",
"Drop or impact during shipping or site transport",
"Perform full inspection: hydraulic lines, sensors, structural frame, heater connections before use.",
"","All","Setup",4,true,
"SAFETY: Do not operate a machine with suspected transport damage until inspection is complete."},

{"G07","General",{"calibration","zero","required","startup"},
"Machine zero calibration required at job start",
"Calibration procedure skipped",
"Run drag calibration and sensor zero procedure via DataLogger before first fusion of each shift.",
"","All","Setup",3,false,""},

{"G08","General",{"electrofusion","ef","resistance","out of spec"},
"Electrofusion coupling resistance reading out of specification",
"Wrong coupling for pipe SDR, damaged coupling terminals, or controller fault",
"Verify coupling barcode scan matches pipe spec. Check terminal connections. Test controller output voltage.",
"EF-CTL EF Controller","All","EF Fusion",5,true,
"SAFETY: Never energize an EF coupling with incorrect resistance — risk of fire or explosion."},

{"G09","General",{"operator","procedure","error","wrong"},
"Operator procedure deviation identified by DataLogger",
"Insufficient training or deviation from McElroy University certified procedure",
"Review McElroy University procedure for pipe size and material. Retrain operator before next fusion.",
"","All","Any",4,false,""},

{"G10","General",{"unknown","general","anomaly","no match"},
"General machine anomaly — no specific KB match",
"Unknown or combination fault",
"Document all symptoms precisely. Contact McElroy field service with machine serial number and DataLogger export.",
"","All","Any",2,false,""}

}; // end return
}

// ─── Global KB instance ────────────────────────────────────────
inline const std::vector<Problem>& get_kb() {
static const std::vector<Problem> KB = build_kb();
return KB;
}

// ─── Multi-keyword scorer ──────────────────────────────────────
inline const Problem* best_match(const std::string& input_lower) {
const Problem* best = nullptr;
int score = 0;
for (const auto& p : get_kb()) {
int s = 0;
for (const auto& kw : p.keywords)
if (input_lower.find(kw) != std::string::npos) s++;
if (s > score) { score = s; best = &p; }
}
return best; // nullptr = no match
}

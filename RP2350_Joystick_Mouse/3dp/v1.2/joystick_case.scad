// OPEN-SMART 4-pin joystick enclosure v1.2
// Units: mm. PCB underside z=0; pin row on +X side.
// Top cap is captive: split is vertical, through the joystick axis.
// Set part to "left", "right", "assembly", "exploded", or "print".
part = "assembly";
$fn = 80;
eps = 0.02;

// Measured PCB and joystick body
pcb_x = 23.95;
pcb_y = 23.95;
pcb_t = 1.60;
body_x = 17.70;
body_y = 17.70;
body_left = 0.75;
body_y_offset = (pcb_y-body_y)/2; // symmetric; annotated 3.45+17.7+3.45 conflicts with PCB size
body_top = 10.0;                 // measured from PCB underside
cap_top = 14.5;
shaft_d = 5.9;
travel_xy = 2.0;
axis_x = body_left + body_x/2;
axis_y = body_y_offset + body_y/2;
split_x = axis_x;

// Clearances and envelope
pcb_clear = 0.25;       // per side, not total
pcb_z_clear = 0.25;
body_clear = 0.45;
wall_x = 2.0;           // measured outward from PCB edge
wall_y = 2.60;          // includes screw cheeks
corner_r = 1.60;
wire_depth = 3.2;      // free space below PCB
floor_t = 1.4;
roof_t = 1.2;
roof_clear = 0.4;
// Shaft opening: 5.9 + 2*2.0 = 9.9 mm for radial travel of 2 mm.
// If both axes reach 2 mm simultaneously, increase to 12.2 mm.
opening_d = 10.5;
// Recess below the lip retains the previous disk envelope.
// Actual disk diameter and top height are not measured.
under_opening_d = 20.5;
opening_lip_t = 0.6; // 3 layers at 0.2 mm; adjust after checking disk clearance
assert(opening_lip_t > 0 && opening_lip_t <= roof_t);
assert(opening_d <= under_opening_d);

// M2 x 8 mm, 2 pcs, pan/socket head. Tap the receiving holes M2.
screw_clear_d = 2.25;
screw_head_d = 4.3;
screw_pilot_d = 1.65;
screw_length = 8;
screw_seat_depth = 3.0; // head seating face to split plane
screw_thread_depth = 6.0;
screw_z = 5.7;
screw_y = 0.35;

// Cable exit: open to LEFT/RIGHT seam, not to the outside wall.
// Offset bottom seam lets LEFT support PCB while RIGHT slides in from +X.
pin_x = pcb_x - 1.75;
pin_pitch = 2.54;
pin_count = 4;
bottom_split_x = 19.5;  // 2.70 mm left of pin center, measured from PCB left edge
bottom_split_z = 0;     // seam steps at PCB underside
wire_end_x = 24.0;      // retain 1.95 mm outer wall strip
wire_slot_y = (pin_count-1)*pin_pitch + 4.0;
wire_y = axis_y;        // row centered provisionally
wire_slot_z = 0.10;     // cut through floor and under-board support; overlaps PCB pocket

xmin = -wall_x;
xmax = pcb_x+wall_x;
ymin = -wall_y;
ymax = pcb_y+wall_y;
zmin = -wire_depth-floor_t;
zmax = body_top+roof_clear+roof_t;

module rect_prism(x0,x1,y0,y1,z0,z1) {
    translate([x0,y0,z0]) cube([x1-x0,y1-y0,z1-z0]);
}
module rounded_prism(x0,x1,y0,y1,z0,z1,r) {
    translate([0,0,z0]) linear_extrude(height=z1-z0)
        hull() for(x=[x0+r,x1-r],y=[y0+r,y1-r]) translate([x,y]) circle(r=r);
}
module bore_x(x0,x1,y,z,d) {
    translate([x0,y,z]) rotate([0,90,0]) cylinder(h=x1-x0,d=d);
}
module shell() {
    difference() {
        rounded_prism(xmin,xmax,ymin,ymax,zmin,zmax,corner_r);
        // Lower pocket leaves continuous edge support rails (1.2 mm nominal).
        rect_prism(1.2,pcb_x-1.2,1.2,pcb_y-1.2,-wire_depth,eps);
        // PCB slides in from the split face. 0.25 mm XY and Z play.
        rect_prism(-pcb_clear,pcb_x+pcb_clear,-pcb_clear,pcb_y+pcb_clear,-eps,pcb_t+pcb_z_clear);
        // Above-board terminal and solder fillet clearance, while keeping edge retainers.
        rect_prism(-pcb_clear,pcb_x+pcb_clear,0.85,pcb_y-0.85,pcb_t+pcb_z_clear-eps,3.3);
        // Body / metal housing cavity. Wide in X for terminals; y cheeks support screws.
        rect_prism(-pcb_clear,pcb_x+pcb_clear,body_y_offset-body_clear,body_y_offset+body_y+body_clear,3.3-eps,body_top+roof_clear);
        // Split opening captures the neck without having to remove the cap.
        translate([axis_x,axis_y,body_top+roof_clear-eps]) cylinder(h=roof_t+2*eps,d=opening_d);
        // Hidden counterbore: keep the small external opening, clear moving lower disk.
        translate([axis_x,axis_y,body_top+roof_clear-eps])
            cylinder(h=roof_t-opening_lip_t+eps,d=under_opening_d);
        // Seam-open cable relief; RIGHT has no material in the wire path as it slides in.
        rect_prism(bottom_split_x,wire_end_x,wire_y-wire_slot_y/2,wire_y+wire_slot_y/2,zmin-eps,wire_slot_z);
        // Two screw access bores, then clearance shaft, then blind tapped receiver.
        for(y=[screw_y,pcb_y-screw_y]) {
            bore_x(xmin-eps,split_x-screw_seat_depth,y,screw_z,screw_head_d);
            bore_x(split_x-screw_seat_depth-eps,split_x+eps,y,screw_z,screw_clear_d);
            bore_x(split_x-eps,split_x+screw_thread_depth,y,screw_z,screw_pilot_d);
        }
    }
}
module left() {
    intersection() {
        shell();
        union() {
            rect_prism(xmin-eps,split_x,ymin-eps,ymax+eps,zmin-eps,zmax+eps);
            rect_prism(split_x-eps,bottom_split_x,ymin-eps,ymax+eps,zmin-eps,bottom_split_z);
        }
    }
}
module right() {
    intersection() {
        shell();
        union() {
            rect_prism(bottom_split_x,xmax+eps,ymin-eps,ymax+eps,zmin-eps,zmax+eps);
            rect_prism(split_x,bottom_split_x+eps,ymin-eps,ymax+eps,bottom_split_z,zmax+eps);
        }
    }
}
module assembly(explode=0) {
    color([0.20,0.40,0.75]) translate([-explode/2,0,0]) render() left();
    color([0.20,0.65,0.40]) translate([explode/2,0,0]) render() right();
}
module mock_joystick() {
    color([0.70,0.13,0.15]) rect_prism(0,pcb_x,0,pcb_y,0,pcb_t);
    color([0.70,0.72,0.75]) rect_prism(body_left,body_left+body_x,body_y_offset,body_y_offset+body_y,pcb_t,body_top);
    // Lower disk/cap are illustrative only; diameter and underside height unmeasured.
    color([0.12,0.12,0.13]) translate([axis_x,axis_y,body_top]) cylinder(d=14,h=0.7);
    color([0.15,0.15,0.15]) translate([axis_x,axis_y,body_top]) cylinder(d=shaft_d,h=cap_top-body_top-1.2);
    color([0.18,0.18,0.19]) translate([axis_x,axis_y,cap_top-1.2]) cylinder(d=12,h=1.2);
    for(i=[0:pin_count-1]) color([0.72,0.30,0.15])
        translate([pin_x,wire_y+(i-(pin_count-1)/2)*pin_pitch,-wire_depth-5]) cylinder(d=0.9,h=wire_depth+5);
}
if(part=="left") translate([0,0,-zmin]) left();
else if(part=="right") translate([0,0,-zmin]) right();
else if(part=="print") {
    translate([-split_x-3,0,-zmin]) left();
    translate([-split_x+3,0,-zmin]) right();
}
else if(part=="exploded") { assembly(13); mock_joystick(); }
else if(part=="empty") assembly();
else if(part=="bottom_exploded") assembly(10);
else if(part=="section") intersection() { union() { assembly(); mock_joystick(); } rect_prism(xmin-1,xmax+1,wire_y, ymax+1,zmin-8,zmax+8); }
else { assembly(); mock_joystick(); }

// Notes: exported STL pieces exclude the mock PCB. Use 2 M2x8 screws.
// Do not use an upper/lower horizontal lid: the joystick cap cannot be removed.

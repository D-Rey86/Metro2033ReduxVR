"""Prepare private articulation fixtures from an audited rig and native palette.

Measured convention: archive XYZW rotation transposed for column vectors,
parent-first bind composition, animated_global = skin * bind_global. The
convention was discriminated using captured invariant child translations.
No runtime changes. Never publish generated game-derived fixture data.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import math

import numpy as np


def local_matrix(bone):
    x,y,z,w=bone["rotation4"]
    matrix=np.eye(4)
    matrix[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],
                           [2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],
                           [2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]]).T
    matrix[:3,3]=bone["translation3"]
    return matrix


def prepare(report,palette,part,side):
    bones=report["skeleton"]["bones"]
    names={bone["name"]:bone for bone in bones}
    bind={}
    def evaluate(name):
        if not name:return np.eye(4)
        if name not in bind:bind[name]=evaluate(names[name]["parent"])@local_matrix(names[name])
        return bind[name]
    for name in names:evaluate(name)
    part_record=next(record for record in report["mesh"]["parts"] if record["part"]==part)
    mapping={record["name"]:record for record in part_record["palette"]}
    palm=f"bip01_{side}_hand"
    if palm not in mapping:raise ValueError("Selected mesh lacks palm palette entry")
    animated={}
    for name,item in mapping.items():
        start=item["first_float4"]
        if start+3>len(palette):raise ValueError("Palette shorter than audited part mapping")
        skin=np.eye(4);skin[:3]=palette[start:start+3]
        animated[name]=skin@bind[name]
    joints=[]
    indices={}
    for digit,chain in report["skeleton"]["chains"][side]["fingers"].items():
        for name in chain:
            if name not in animated:raise ValueError("Missing finger entry in selected part")
            parent=names[name]["parent"]
            if parent != palm and parent not in indices:raise ValueError("Finger records must be parent-first")
            closed=np.linalg.inv(animated[parent])@animated[name]
            joints.append(dict(name=name,base_row=mapping[name]["base_row"],digit=int(digit),
                               parent=indices.get(parent,-1),bind_local=local_matrix(names[name])[:3].tolist(),
                               closed_local=closed[:3].tolist(),inverse_bind_global=np.linalg.inv(bind[name])[:3].tolist()))
            indices[name]=len(joints)-1
    if not 0<len(joints)<=20:raise ValueError("Unsupported finger joint count")
    result=dict(schema=1,count=len(joints),palm_base_row=mapping[palm]["base_row"],
                bind_palm=bind[palm][:3].tolist(),joints=joints)
    raw=struct.pack("<4sIII",b"HFP1",len(joints),result["palm_base_row"],palette.size)
    raw+=np.asarray(result["bind_palm"],dtype="<f4").tobytes()
    for joint in joints:
        raw+=struct.pack("<IIi",joint["base_row"],joint["digit"],joint["parent"])
        for field in ("bind_local","closed_local","inverse_bind_global"):
            raw+=np.asarray(joint[field],dtype="<f4").tobytes()
    raw+=palette.astype("<f4").tobytes()
    return result,raw


def reference_samples(rig,palette):
    # Independent rotation oracle: polar factor plus Rodrigues exponential,
    # rather than the C++ trace-to-quaternion and quaternion-SLERP code.
    def rotation_at(first,last,fraction):
        left,_,right=np.linalg.svd(first);r0=left@right
        left,_,right=np.linalg.svd(last);r1=left@right
        change=r0.T@r1
        cosine=float(np.clip((np.trace(change)-1)*.5,-1,1))
        angle=math.acos(cosine)
        if angle<1e-8:return r0
        skew=(change-change.T)*.5
        if abs(math.sin(angle))>1e-6:axis=np.array([skew[2,1],skew[0,2],skew[1,0]])/math.sin(angle)
        else:
            values,vectors=np.linalg.eig(change)
            axis=np.real(vectors[:,np.argmin(np.abs(values-1))]);axis/=np.linalg.norm(axis)
            if np.dot(axis,[skew[2,1],skew[0,2],skew[1,0]])<0:axis=-axis
        x,y,z=axis;cross=np.array([[0,-z,y],[z,0,-x],[-y,x,0]])
        return r0@(np.eye(3)+math.sin(angle*fraction)*cross+(1-math.cos(angle*fraction))*(cross@cross))
    def full(rows):
        result=np.eye(4);result[:3]=rows;return result
    palm_skin=full(palette[rig["palm_base_row"]+1:rig["palm_base_row"]+4])
    bind_palm=full(rig["bind_palm"])
    curls=[np.full(5,fraction/20) for fraction in range(21)]
    curls.extend(np.eye(5));curls.append(np.array([.15,.85,.3,.7,.5]))
    raw=struct.pack("<4sII",b"HFO1",len(curls),rig["count"])
    for control in curls:
        matrices=[];skins=[]
        for item in rig["joints"]:
            fraction=control[item["digit"]]
            first,last=full(item["bind_local"]),full(item["closed_local"])
            if fraction==0:local=first
            elif fraction==1:local=last
            else:
                local=np.eye(4);local[:3,:3]=rotation_at(first[:3,:3],last[:3,:3],fraction)
                local[:3,3]=first[:3,3]*(1-fraction)+last[:3,3]*fraction
            world=local if item["parent"]<0 else matrices[item["parent"]]@local
            matrices.append(world)
            skins.append((palm_skin@bind_palm@world@full(item["inverse_bind_global"]))[:3])
        raw+=np.asarray(control,dtype="<f4").tobytes()+np.asarray(skins,dtype="<f4").tobytes()
    return raw


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--rig-report",type=Path,required=True)
    parser.add_argument("--palette",type=Path,required=True)
    parser.add_argument("--part",type=int,required=True)
    parser.add_argument("--side",choices=("l","r"),required=True)
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    if args.output.exists():raise ValueError("Output exists; preserve prior fixture")
    palette=np.fromfile(args.palette,dtype="<f4")
    if palette.size%4 or not np.isfinite(palette).all():raise ValueError("Invalid float4 palette")
    report=json.loads(args.rig_report.read_text())
    result,raw=prepare(report,palette.reshape(-1,4),args.part,args.side)
    args.output.mkdir(parents=True)
    (args.output/"rig.bin").write_bytes(raw)
    (args.output/"oracle.bin").write_bytes(reference_samples(result,palette.reshape(-1,4)))
    result.update(evidence="STATIC measured bind reconstruction and historical native pose; no runtime acceptance",
                  source_report=str(args.rig_report.resolve()),source_palette=str(args.palette.resolve()),
                  palette_sha256=hashlib.sha256(args.palette.read_bytes()).hexdigest(),fixture_sha256=hashlib.sha256(raw).hexdigest())
    (args.output/"rig.json").write_text(json.dumps(result,indent=2)+"\n")
    print("Prepared",len(result["joints"]),"named finger joints; palm row",result["palm_base_row"])


if __name__=="__main__":main()

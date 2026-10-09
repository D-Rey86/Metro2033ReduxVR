"""Audit private submitted-hand/camera observations without touching the game.

The rendered route inverse(V_new) * correction * submitted is compared with
the independently observed native camera route inverse(V_old) * submitted.
Requires NumPy. Captures stay private; this tool contains no native asset data.
This establishes the sampled coordinate contract, not item grip fit or throwing.
"""
import argparse
import json
from pathlib import Path

import numpy as np


def affine(values):
    matrix = np.eye(4)
    matrix[:3] = np.asarray(values, dtype=float).reshape(3, 4)
    if not np.isfinite(matrix).all():
        raise ValueError("Non-finite captured matrix")
    return matrix


def audit(path):
    samples = []
    for line in path.read_text().splitlines():
        event = json.loads(line)
        if event.get("type") == "error":
            raise ValueError("Probe reported an error")
        record = event.get("payload", {})
        if "error" in record:
            raise ValueError("Observation failed")
        if "parent" not in record:
            continue
        submitted = affine(record["parent"])
        if record.get("modelGrip") is not None:
            submitted = submitted @ affine(record["modelGrip"])
        view = affine(record["view"])
        correction = affine(record["correction"])
        rendered_world = np.linalg.inv(view) @ correction @ submitted
        old_camera = np.eye(4)
        old_camera[:3, :3] = np.asarray(record["oldR"]).reshape(3, 3).T
        old_camera[:3, 3] = record["oldCamera"]
        native_world = old_camera @ submitted
        rotation = rendered_world[:3, :3]
        determinant = float(np.linalg.det(rotation))
        orthogonality_error = float(np.max(abs(rotation.T @ rotation - np.eye(3))))
        world_error = float(np.max(abs(rendered_world - native_world)))
        # Input chart consistency is independent of any item attachment.
        head_error = 0.0
        if "headModel" in record:
            head_error = float(np.max(abs(correction @ affine(record["parent"])
                                         - affine(record["headModel"]))))
        cached_world_error = physical_chart_error = 0.0
        if "world" in record:
            if (record["valid"] != 1 or record["frame"] != record["current"]
                    or record["frame"] != record["snapshotFrame"]
                    or record["generation"] != str(record["currentGeneration"])
                    or record["epoch"] != record["bodyEpoch"]
                    or record["device"] != record["hand"] + 1):
                raise ValueError("Private compiled hand-frame identity mismatch")
            cached_world_error = float(np.max(abs(affine(record["world"]) - rendered_world)))
            head_chart = correction @ submitted
            head_chart[:3, 3] += record["eye"][:3]
            head_chart[:3] *= np.array([1., 1., -1.])[:, None] / record["scale"]
            expected_tracking = affine(record["head"]) @ head_chart
            physical_chart_error = float(np.max(abs(expected_tracking - affine(record["tracking"]))))
        if (abs(determinant - 1) >= .001 or orthogonality_error >= .001
                or world_error >= .0001 or head_error >= .0001
                or cached_world_error >= .0001 or physical_chart_error >= .0001):
            raise ValueError(f"Coordinate contract failed at frame {record['frame']}")
        samples.append(dict(frame=record["frame"], determinant=determinant,
                            orthogonality_error=orthogonality_error,
                            world_error=world_error, head_error=head_error,
                            hand=record.get("hand"), cached_world_error=cached_world_error,
                            physical_chart_error=physical_chart_error,
                            world_origin=rendered_world[:3, 3].tolist()))
    if len(samples) < 2 or len({r["frame"] for r in samples}) < 2:
        raise ValueError("No multi-frame positive control")
    return dict(source=str(path.resolve()), samples=len(samples),
                max_world_error=max(r["world_error"] for r in samples),
                max_orthogonality_error=max(r["orthogonality_error"] for r in samples),
                max_head_error=max(r["head_error"] for r in samples),
                max_cached_world_error=max(r["cached_world_error"] for r in samples),
                max_physical_chart_error=max(r["physical_chart_error"] for r in samples),
                determinant_range=[min(r["determinant"] for r in samples),
                                   max(r["determinant"] for r in samples)],
                scope="Sampled submitted-hand coordinate agreement; item grips, "
                      "physical throw feel and other pose/context cases are not established",
                records=samples)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    result = audit(args.capture)
    if args.output:
        with args.output.open("x") as stream:
            json.dump(result, stream, indent=2)
    print(json.dumps({k: v for k, v in result.items() if k != "records"}, indent=2))

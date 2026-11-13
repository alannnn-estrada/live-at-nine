import json

import mcp


mcp.init()
actor_tools = "editor_toolset.toolsets.actor.ActorTools"
object_tools = "editor_toolset.toolsets.object.ObjectTools"
base = "/Game/_Game/Maps/L_Fernwick_StylizedExperiment.L_Fernwick_StylizedExperiment:PersistentLevel."
tower_mesh = {"refPath": "/Game/_Game/ExperimentalEnvironment/StaticMeshes/SM_Exp_TowerFacade.SM_Exp_TowerFacade"}
house_mesh = {"refPath": "/Game/_Game/ExperimentalEnvironment/StaticMeshes/SM_Exp_HouseFacade.SM_Exp_HouseFacade"}
cube_class = {"refPath": "/Script/Engine.StaticMeshComponent"}


def result(call):
    return json.loads(call["content"][0]["text"])["returnValue"]


def components(actor):
    return result(mcp.tool("call_tool", {
        "toolset_name": actor_tools,
        "tool_name": "get_components",
        "arguments": {"actor": actor},
    }))


def props(component, names):
    value = result(mcp.tool("call_tool", {
        "toolset_name": object_tools,
        "tool_name": "get_properties",
        "arguments": {"instance": component, "properties": names},
    }))
    return json.loads(value)


def add_or_update(actor, known_components, name, mesh, location, rotation, scale):
    path = f"{actor['refPath']}.{name}"
    component = next((c for c in known_components if c["refPath"] == path), None)
    if component is None:
        component = result(mcp.tool("call_tool", {
            "toolset_name": actor_tools,
            "tool_name": "add_component",
            "arguments": {"owner": actor, "component_type": cube_class, "name": name},
        }))
        known_components.append(component)
    values = {
        "staticMesh": mesh,
        "relativeLocation": location,
        "relativeRotation": rotation,
        "relativeScale3D": scale,
        "overrideMaterials": [],
    }
    result(mcp.tool("call_tool", {
        "toolset_name": object_tools,
        "tool_name": "set_properties",
        "arguments": {"instance": component, "values": json.dumps(values)},
    }))


created = 0
for actor_index, prefix, mesh in [(1, "Tower", tower_mesh), (2, "House", house_mesh)]:
    actor = {"refPath": base + f"Actor_{actor_index}"}
    current = components(actor)
    for component in current[:]:
        name = component["refPath"].split(".")[-1]
        if not name.startswith(prefix):
            continue
        transform = props(component, ["relativeLocation", "relativeScale3D"])
        location = transform["relativeLocation"]
        scale = transform["relativeScale3D"]
        x, y, z = location["x"], location["y"], location["z"]
        sx, sy, sz = scale["x"], scale["y"], scale["z"]
        if prefix == "Tower":
            faces = [
                ("YNeg", {"x": x, "y": y - sy * 50, "z": z}, 0, sx),
                ("YPos", {"x": x, "y": y + sy * 50, "z": z}, 180, sx),
                ("XNeg", {"x": x - sx * 50, "y": y, "z": z}, 270, sy),
                ("XPos", {"x": x + sx * 50, "y": y, "z": z}, 90, sy),
            ]
            for face, panel_location, yaw, width_scale in faces:
                add_or_update(
                    actor,
                    current,
                    f"EXP_Detail_{name}_{face}",
                    tower_mesh,
                    panel_location,
                    {"pitch": 0, "yaw": yaw, "roll": 0},
                    {"x": width_scale, "y": 1, "z": sz},
                )
                created += 1
        else:
            add_or_update(
                actor,
                current,
                f"EXP_Detail_{name}_Front",
                house_mesh,
                {"x": x - sx * 50, "y": y, "z": z},
                {"pitch": 0, "yaw": 270, "roll": 0},
                {"x": sy, "y": 1, "z": sz},
            )
            created += 1

print(f"Updated facade panels: {created}")

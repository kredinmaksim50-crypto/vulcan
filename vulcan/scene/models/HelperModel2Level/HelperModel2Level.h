#pragma once



struct SceneObject;
struct PBRMaterialInput;
struct MeshData;

void setupPBRMaterial(SceneObject* obj, const PBRMaterialInput* pbrInput);
void sendVertexAndIndexToGPU(SceneObject* obj, const MeshData& mesh);
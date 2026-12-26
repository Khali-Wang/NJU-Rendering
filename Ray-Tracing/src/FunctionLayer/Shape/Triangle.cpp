#include "Triangle.h"
#include <FunctionLayer/Acceleration/Linear.h>
//--- Triangle ---
Triangle::Triangle(int _primID, int _vtx0Idx, int _vtx1Idx, int _vtx2Idx,
                   const TriangleMesh *_mesh)
    : primID(_primID), vtx0Idx(_vtx0Idx), vtx1Idx(_vtx1Idx), vtx2Idx(_vtx2Idx),
      mesh(_mesh) {
  Point3f vtx0 = mesh->transform.toWorld(mesh->meshData->vertexBuffer[vtx0Idx]),
          vtx1 = mesh->transform.toWorld(mesh->meshData->vertexBuffer[vtx1Idx]),
          vtx2 = mesh->transform.toWorld(mesh->meshData->vertexBuffer[vtx2Idx]);
  boundingBox.Expand(vtx0);
  boundingBox.Expand(vtx1);
  boundingBox.Expand(vtx2);
  this->geometryID = mesh->geometryID;
}

bool Triangle::rayIntersectShape(Ray& ray, int* primID, float* u,
    float* v) const {
    //* todo 实现三角形与光线求交
    Point3f origin = ray.origin;
    Vector3f direction = ray.direction;
    // get 3 vertex position of Triangle
    Point3f vtx0 = mesh->transform.toWorld(mesh->meshData->vertexBuffer[vtx0Idx]),
        vtx1 = mesh->transform.toWorld(mesh->meshData->vertexBuffer[vtx1Idx]),
        vtx2 = mesh->transform.toWorld(mesh->meshData->vertexBuffer[vtx2Idx]);
    // calculate N
    Vector3f v0v1 = vtx1 - vtx0, v0v2 = vtx2 - vtx0;
    Vector3f N = normalize(cross(v0v1, v0v2)); //definition of NormalVector: len = 1
    // calculate t
    Vector3f o = Vector3f(origin[0], origin[1], origin[2]),
        d = direction,
        v0 = Vector3f(vtx0[0], vtx0[1], vtx0[2]);
    float down = dot(N, d);
    if (down == 0.0f) return false; // Ray parallel or in Plane
    float t = (dot(N, v0) - dot(N, o)) / down;
    if (t < ray.tNear || t > ray.tFar) return false;

    Point3f P = origin + t * direction; // Ray & Plane's intersection Point

    Vector3f AB = vtx1 - vtx0, AP = P - vtx0;
    Vector3f BC = vtx2 - vtx1, BP = P - vtx1;
    Vector3f CA = vtx0 - vtx2, CP = P - vtx2;
    Vector3f a = cross(AB, AP), b = cross(BC, BP), c = cross(CA, CP);
    float ab = dot(a, b), ac = dot(a, c);

    if(ab >= 0 && ac > 0) { // ab same and ac same
      ray.tFar = t;
      *primID = this->primID;
      // o + td = v0 + u(v1 - v0) + v(v2 - v0)
      *u = c.length() / N.length(); // S:acp / S:abc
      *v = a.length() / N.length(); // S:abp / S:abc
      return true;
    }

    return false;
}

void Triangle::fillIntersection(float distance, int primID, float u, float v,
                                Intersection *intersection) const {
  // 该函数实际上不会被调用
  return;
}

//--- TriangleMesh ---
TriangleMesh::TriangleMesh(const Json &json) : Shape(json) {
  const auto &filepath = fetchRequired<std::string>(json, "file");
  meshData = MeshData::loadFromFile(filepath);
}

RTCGeometry TriangleMesh::getEmbreeGeometry(RTCDevice device) const {
  RTCGeometry geometry = rtcNewGeometry(device, RTC_GEOMETRY_TYPE_TRIANGLE);

  float *vertexBuffer = (float *)rtcSetNewGeometryBuffer(
      geometry, RTC_BUFFER_TYPE_VERTEX, 0, RTC_FORMAT_FLOAT3, 3 * sizeof(float),
      meshData->vertexCount);
  for (int i = 0; i < meshData->vertexCount; ++i) {
    Point3f vertex = transform.toWorld(meshData->vertexBuffer[i]);
    vertexBuffer[3 * i] = vertex[0];
    vertexBuffer[3 * i + 1] = vertex[1];
    vertexBuffer[3 * i + 2] = vertex[2];
  }

  unsigned *indexBuffer = (unsigned *)rtcSetNewGeometryBuffer(
      geometry, RTC_BUFFER_TYPE_INDEX, 0, RTC_FORMAT_UINT3,
      3 * sizeof(unsigned), meshData->faceCount);
  for (int i = 0; i < meshData->faceCount; ++i) {
    indexBuffer[i * 3] = meshData->faceBuffer[i][0].vertexIndex;
    indexBuffer[i * 3 + 1] = meshData->faceBuffer[i][1].vertexIndex;
    indexBuffer[i * 3 + 2] = meshData->faceBuffer[i][2].vertexIndex;
  }
  rtcCommitGeometry(geometry);
  return geometry;
}

bool TriangleMesh::rayIntersectShape(Ray &ray, int *primID, float *u,
                                     float *v) const {
  //* 当使用embree加速时，该方法不会被调用
  int geomID = -1;
  return acceleration->rayIntersect(ray, &geomID, primID, u, v);
}

void TriangleMesh::fillIntersection(float distance, int primID, float u,
                                    float v, Intersection *intersection) const {
  //* todo 填充光线与三角网格求交得到的交点信息
  intersection->distance = distance;
  intersection->shape = this;
  std::array<DataIndex, 3> triangle = meshData->faceBuffer[primID];
  DataIndex vtx0 = triangle[0], vtx1 = triangle[1], vtx2 = triangle[2];
  //vtx0.vertexIndex
  float z = 1.0f - u - v;
  //* 1. 在三角形内部用插值计算交点坐标
  Point3f p0 = transform.toWorld(meshData->vertexBuffer[vtx0.vertexIndex]),
          p1 = transform.toWorld(meshData->vertexBuffer[vtx1.vertexIndex]),
          p2 = transform.toWorld(meshData->vertexBuffer[vtx2.vertexIndex]);
  intersection->position = Point3f(z * p0[0] + u * p1[0] + v * p2[0],
      z * p0[1] + u * p1[1] + v * p2[1],
      z * p0[2] + u * p2[2] + v * p2[2]);
  //* 2. 在三角形内部用插值计算法线：calculate sum of all normalvector and normalize
  if(!meshData->normalBuffer.empty()){
      Vector3f n0 = transform.toWorld(meshData->normalBuffer[vtx0.normalIndex]),
          n1 = transform.toWorld(meshData->normalBuffer[vtx1.normalIndex]),
          n2 = transform.toWorld(meshData->normalBuffer[vtx0.normalIndex]);
      intersection->normal = normalize(z * n0 + u * n1 + v * n2);
  }
  else{
    intersection->normal = normalize(cross(Vector3f(p1 - p0), Vector3f(p2 - p0)));
  }
  //* 3. 在三角形内部用插值计算纹理坐标
  if(!meshData->texcodBuffer.empty()){
    Vector2f n0 = meshData->texcodBuffer[vtx0.texcodIndex],
        n1 = meshData->texcodBuffer[vtx1.texcodIndex],
        n2 = meshData->texcodBuffer[vtx0.texcodIndex];
    intersection->texCoord = z * n0 + u * n1 + v * n2;
  }
  else{
    intersection->texCoord = Vector2f(0.0f, 0.0f);
  }
  //* 4. 在三角形内部用插值计算交点的切线和副切线: same as others
  Vector3f tangent{1.f, 0.f, .0f};
  Vector3f bitangent;
  if (std::abs(dot(tangent, intersection->normal)) > .9f) {
    tangent = Vector3f(.0f, 1.f, .0f);
  }
  bitangent = normalize(cross(tangent, intersection->normal));
  tangent = normalize(cross(intersection->normal, bitangent));
  intersection->tangent = tangent;
  intersection->bitangent = bitangent;
}

void TriangleMesh::initInternalAcceleration() {
  acceleration = Acceleration::createAcceleration();
  int primCount = meshData->faceCount;
  for (int primID = 0; primID < primCount; ++primID) {
    int vtx0Idx = meshData->faceBuffer[primID][0].vertexIndex,
        vtx1Idx = meshData->faceBuffer[primID][1].vertexIndex,
        vtx2Idx = meshData->faceBuffer[primID][2].vertexIndex;
    std::shared_ptr<Triangle> triangle =
        std::make_shared<Triangle>(primID, vtx0Idx, vtx1Idx, vtx2Idx, this);
    acceleration->attachShape(triangle);
  }
  acceleration->build();
  // TriangleMesh的包围盒就是其内部加速结构的包围盒
  boundingBox = acceleration->boundingBox;
}
REGISTER_CLASS(TriangleMesh, "triangle")

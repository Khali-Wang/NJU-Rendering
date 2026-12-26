#include "AABB.h"

Point3f minP(const Point3f &p1, const Point3f &p2) {
  return Point3f{std::min(p1[0], p2[0]), std::min(p1[1], p2[1]),
                 std::min(p1[2], p2[2])};
}

Point3f maxP(const Point3f &p1, const Point3f &p2) {
  return Point3f{std::max(p1[0], p2[0]), std::max(p1[1], p2[1]),
                 std::max(p1[2], p2[2])};
}

AABB AABB::Union(const AABB &other) const {
  Point3f min = minP(other.pMin, pMin), max = maxP(other.pMax, pMax);
  return AABB{min, max};
}

void AABB::Expand(const AABB &other) {
  pMin = minP(pMin, other.pMin);
  pMax = maxP(pMax, other.pMax);
}

AABB AABB::Union(const Point3f &other) const {
  Point3f min = minP(other, pMin), max = maxP(other, pMax);
  return AABB{min, max};
}

void AABB::Expand(const Point3f &other) {
  pMin = minP(pMin, other);
  pMax = maxP(pMax, other);
}

bool AABB::Overlap(const AABB &other) const {
  for (int dim = 0; dim < 3; ++dim) {
    if (pMin[dim] > other.pMax[dim] || pMax[dim] < other.pMin[dim]) {
      return false;
    }
  }
  return true;
}

bool AABB::RayIntersect(const Ray &ray, float *tMin, float *tMax) const {
  //* todo 实现AABB与光线求交
  float tNears[3], tFars[3]; //store x,y,z dimension tNear, tFar
  for(int i = 0; i < 3; i++){ // x: i == 0, y: i == 1, z: i == 2
    float near = pMin[i], far = pMax[i]; // e.g. x0 x1
    float tnear = (near - ray.origin[i]) / ray.direction[i]; // (x - ox) / dx
    float tfar = (far - ray.origin[i]) / ray.direction[i];
    tNears[i] = std::min(tnear, tfar);
    tFars[i] = std::max(tnear, tfar);
  }
  // if one elem in tNears > one elem in tFars, then return false
  // turn to contrary: all elems in tNears < all elems in tFars, then return true, max of tNears < min of tFars
  float max_of_tNears = std::max(std::max(tNears[0], tNears[1]), tNears[2]);
  float min_of_tFars = std::min(std::min(tFars[0], tFars[1]), tFars[2]);
  if(max_of_tNears < min_of_tFars){
    if(tMin != nullptr){
      *tMin = max_of_tNears;
    }
    if(tMax != nullptr){
      *tMax = min_of_tFars;
    }
    return true;
  }
  return false;
}

Point3f AABB::Center() const {
  return Point3f{(pMin[0] + pMax[0]) * .5f, (pMin[1] + pMax[1]) * .5f,
                 (pMin[2] + pMax[2]) * .5f};
}

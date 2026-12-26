#pragma once
#include "Acceleration.h"

class BVH : public Acceleration{ //inherit from Acceleration
protected:
    static constexpr int bvhLeafMaxSize = 64;
    struct BVHNode;
    BVHNode * root;
    std::vector<std::shared_ptr<Shape>> orderedShapes;
    // std::vector<std::shared_ptr<Shape>> shapes; //inherit
public:
    BVHNode* recursiveBuild(const AABB& boundingbox,
        int l, int r,
        std::vector<int>& primIDVector,
        std::vector<std::shared_ptr<Shape>>& orderedShapes);
    BVH() = default;
    void build() override;
    bool rayIntersect(Ray &ray, int *geomID, int *primID, float *u, float *v) const override;
    void qSort(std::vector<int>& primIDVector, int l, int r, int split_axis);
    int partition(std::vector<int>& primIDVector, int l, int r, int split_axis);
    bool rayIntersectWithNode(BVHNode* root, Ray &ray, int *geomID, int *primID, float *u, float *v) const;
};

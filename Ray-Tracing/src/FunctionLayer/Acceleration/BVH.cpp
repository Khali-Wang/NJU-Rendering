#include "BVH.h"

struct BVH::BVHNode{
    //* todo BVH节点结构设计
    BVHNode* left;
    BVHNode* right;
    AABB aabb; // store bounding box
    int firstShapeOffset; // if this is a leaf : store first index of Shape in
    int nShape; // if this is a leaf: store num of Shapes in it;
    int splitAxis; // if this is not a leaf : store axis used for split
};

void swap(int& a, int& b){
    int tmp = a;
    a = b;
    b = tmp;
}

int BVH::partition(std::vector<int>& primIDVector, int l, int r, int split_axis){
    //std::cout << "enter partition" << std::endl;
    int pivot = primIDVector[l];
    int prev = l, cur = l + 1; //use cur to find elem '<' pivot
    while(cur < r){
        while(cur < r
            && shapes[primIDVector[cur]]->getAABB().Center()[split_axis]
            >= shapes[pivot]->getAABB().Center()[split_axis]) { // arr[cur] > pivot, find next smaller than pivot
                cur++;
            }

        if(cur >= r) { //cur goes the end
            break;
        }
        else {
            prev++;
            swap(primIDVector[prev], primIDVector[cur]);
            cur++;
        }
    }
    swap(primIDVector[prev], primIDVector[l]);
    return prev;
}

void BVH::qSort(std::vector<int>& primIDVector, int l, int r, int split_axis){
    if(l < r - 1){
        int pivot = partition(primIDVector, l, r, split_axis);
        qSort(primIDVector, l, pivot, split_axis);
        qSort(primIDVector, pivot + 1, r, split_axis);
    }
}

void BVH::build() {
    //AABB sceneBox;
    for (const auto & shape : shapes) {
        //* 自行实现的加速结构请务必对每个shape调用该方法，以保证TriangleMesh构建内部加速结构
        //* 由于使用embree时，TriangleMesh::getAABB不会被调用，因此出于性能考虑我们不在TriangleMesh
        //* 的构造阶段计算其AABB，因此当我们将TriangleMesh的AABB计算放在TriangleMesh::initInternalAcceleration中
        //* 所以请确保在调用TriangleMesh::getAABB之前先调用TriangleMesh::initInternalAcceleration
        shape->initInternalAcceleration();
        boundingBox.Expand(shape->getAABB()); //boundingBox is inherited from Acceleration
    }
    //* todo 完成BVH构建
    int num_of_shapes = shapes.size();
    std::vector<int> primIDVector(num_of_shapes);
    for(int i = 0; i < num_of_shapes; i++){
        primIDVector[i] = i;
    }

    root = recursiveBuild(boundingBox,
                        0, shapes.size(),
                        primIDVector,
                        orderedShapes);

    shapes = orderedShapes;
}

BVH::BVHNode* BVH::recursiveBuild(const AABB& boundingbox,
                            int l, int r,
                            std::vector<int>& primIDVector,
                            std::vector<std::shared_ptr<Shape>> & orderedShapes) {
    //std::cout << "enter recursiveBuild" << std::endl;
    if(r - l <= bvhLeafMaxSize) { // build a leaf node
        BVHNode* node = new BVHNode;
        node->firstShapeOffset = orderedShapes.size();
        node->nShape = r - l;
        node->left = node->right = nullptr;
        for (int i = l; i < r ; ++i) {
            orderedShapes.push_back(shapes[primIDVector[i]]);
        }
        return node;
    }

    //build a none leaf node
    AABB bb;
    for(int i = l; i < r; i++) bb.Expand(shapes[primIDVector[i]]->getAABB().Center());

    Point3f pmin = bb.pMin;
    Point3f pmax = bb.pMax;
    float x = pmax[0] - pmin[0],
        y = pmax[1] - pmin[1],
        z = pmax[2] - pmin[2];
    int axis = 0;
    if(x > z && x > y) {;}
    else if(y > x && y > z) axis = 1;
    else axis = 2;

    BVHNode* ret = new BVHNode;
    ret->splitAxis = axis;
    ret->aabb = boundingbox;
    ret->left = ret->right = nullptr;

    qSort(primIDVector, l, r, axis);

    AABB leftbox, rightbox;

    int mid = (l + r) / 2;
    for(int i = l; i < mid; i++){
        leftbox.Expand(shapes[primIDVector[i]]->getAABB());
    }
    for(int i = mid; i < r; i++){
        rightbox.Expand(shapes[primIDVector[i]]->getAABB());
    }

    ret->left = recursiveBuild(leftbox, l, mid, primIDVector, orderedShapes);
    ret->right = recursiveBuild(rightbox, mid, r, primIDVector, orderedShapes);

    return ret;
}


bool BVH::rayIntersect(Ray &ray, int *geomID, int *primID, float *u, float *v) const {
    //* todo 完成BVH求交
    return rayIntersectWithNode(root, ray, geomID, primID, u, v);
}


bool BVH::rayIntersectWithNode(BVHNode* root, Ray &ray, int *geomID, int *primID, float *u, float *v) const {
    if(root == nullptr) return false;
    //doesn't intersect with root's aabb
    if(!root->aabb.RayIntersect(ray, nullptr, nullptr)) return false;
    //check left and right
    if(!(root->left == nullptr && root->right == nullptr)) { // not a leaf
        if(ray.direction[root->splitAxis] > 0) {
            if(rayIntersectWithNode(root->left, ray, geomID, primID, u, v)) return true;
            else return rayIntersectWithNode(root->right, ray, geomID, primID, u, v);
        }
        else {
            if(rayIntersectWithNode(root->right, ray, geomID, primID, u, v)) return true;
            else return rayIntersectWithNode(root->left, ray, geomID, primID, u, v);
        }
    }
    else { // leaf node
        bool ret = false;
        for(int i = 0; i < root->nShape; i++){
            bool ray_shape_intersect = shapes[root->firstShapeOffset + i]->rayIntersectShape(ray, primID, u, v);
            if(ray_shape_intersect){
                ret = true;
                *geomID = shapes[root->firstShapeOffset + i]->geometryID;
            }
        }
        return ret;
    }
}

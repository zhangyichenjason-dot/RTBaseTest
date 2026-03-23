#pragma once

#include "Core.h"
#include "Sampling.h"

class Ray
{
public:
	Vec3 o;
	Vec3 dir;
	Vec3 invDir;
	Ray()
	{
	}
	Ray(Vec3 _o, Vec3 _d)
	{
		init(_o, _d);
	}
	void init(Vec3 _o, Vec3 _d)
	{
		o = _o;
		dir = _d;
		invDir = Vec3(1.0f / dir.x, 1.0f / dir.y, 1.0f / dir.z);
	}
	Vec3 at(const float t) const
	{
		return (o + (dir * t));
	}
};

class Plane
{
public:
	Vec3 n;
	float d;
	void init(Vec3& _n, float _d)
	{
		n = _n;
		d = _d;
	}
	// Add code here 用来计算光线与平面的交点，返回是否相交以及交点距离t
	bool rayIntersect(Ray& r, float& t)
	{
		float denominator = Dot(n, r.dir);

		// 如果分母接近0，说明光线与平面平行,没有交点,返回false，否则继续计算交点
		if (std::abs(denominator) > 1e-6)
		{
			// 计算 t = -(n.o + d) / (n.d)，PPT raytracing
			float tempT = -(Dot(n, r.o) + d) / denominator;

			// 检查交点是否在光线正前方
			if (tempT >= 0)
			{
				t = tempT;
				return true;
			}
		}
		
		return false;
	}
};

#define EPSILON 0.001f

class Triangle
{
public:
	Vertex vertices[3];
	Vec3 e1; // Edge 1 (v1 - v0)
	Vec3 e2; // Edge 2 (v2 - v0)
	Vec3 n; // Geometric Normal
	float area; // Triangle area
	float d; // For ray triangle if needed
	unsigned int materialIndex;

	void init(Vertex v0, Vertex v1, Vertex v2, unsigned int _materialIndex)
	{
		materialIndex = _materialIndex;
		vertices[0] = v0;
		vertices[1] = v1;
		vertices[2] = v2;

		// 修改预计算边，使其相对于顶点 v0 (Möller-Trumbore 标准做法)
		e1 = vertices[1].p - vertices[0].p;
		e2 = vertices[2].p - vertices[0].p;

		n = e1.cross(e2).normalize();
		area = e1.cross(e2).length() * 0.5f;
		d = Dot(n, vertices[0].p);
	}

	Vec3 centre() const
	{
		return (vertices[0].p + vertices[1].p + vertices[2].p) / 3.0f;
	}
	// Add code here
	bool rayIntersect(const Ray& r, float& t, float& u, float& v) const
	{
		Vec3 pvec = r.dir.cross(e2);
		float det = Dot(e1, pvec);

		// 如果行列式接近0，说明光线与三角形平面平行
		if (det > -1e-6f && det < 1e-6f) return false;
		
		float invDet = 1.0f / det;

		Vec3 tvec = r.o - vertices[0].p;
		u = Dot(tvec, pvec) * invDet;
		if (u < 0.0f || u > 1.0f) return false;

		Vec3 qvec = tvec.cross(e1);
		v = Dot(r.dir, qvec) * invDet;
		if (v < 0.0f || (u + v) > 1.0f) return false;

		t = Dot(e2, qvec) * invDet;

		return t > 1e-4f; // 确保交点在光线前方且避开自遮挡
	}
	void interpolateAttributes(const float alpha, const float beta, const float gamma, Vec3& interpolatedNormal, float& interpolatedU, float& interpolatedV) const
	{
		interpolatedNormal = vertices[0].normal * alpha + vertices[1].normal * beta + vertices[2].normal * gamma;
		interpolatedNormal = interpolatedNormal.normalize();
		interpolatedU = vertices[0].u * alpha + vertices[1].u * beta + vertices[2].u * gamma;
		interpolatedV = vertices[0].v * alpha + vertices[1].v * beta + vertices[2].v * gamma;
	}
	// Add code here
	Vec3 sample(Sampler* sampler, float& pdf)
	{
		return Vec3(0, 0, 0);
	}
	Vec3 gNormal()
	{
		return (n * (Dot(vertices[0].normal, n) > 0 ? 1.0f : -1.0f));
	}
};

class AABB
{
public:
	Vec3 max;
	Vec3 min;
	AABB()
	{
		reset();
	}
	void reset()
	{
		max = Vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX);
		min = Vec3(FLT_MAX, FLT_MAX, FLT_MAX);
	}
	void extend(const Vec3 p)
	{
		max = Max(max, p);
		min = Min(min, p);
	}
	// Add code here
	bool rayAABB(const Ray& r, float& t)
	{
		Vec3 Tmin = (min - r.o) * r.invDir;
		Vec3 l = (max - r.o) * r.invDir;
		Vec3 sl = Min(Tmin, l);
		Vec3 l1 = Max(Tmin, l);
		float ts = std::max(sl.x, std::max(sl.y, sl.z));
		float tl = std::min(l1.x, std::min(l1.y, l1.z));
		t = std::min(ts, tl); 
		return (ts <= tl && tl > 0);
	}
	// Add code here
	bool rayAABB(const Ray& r)
	{
		Vec3 Tmin = (min - r.o) * r.invDir;
		Vec3 l = (max - r.o) * r.invDir;
		Vec3 sl = Min(Tmin, l);
		Vec3 l1 = Max(Tmin, l);
		float ts = std::max(sl.x, std::max(sl.y, sl.z));
		float tl = std::min(l1.x, std::min(l1.y, l1.z));
		return (ts <= tl && tl > 0);
	}
	// Add code here
	float area()
	{
		Vec3 size = max - min;
		return ((size.x * size.y) + (size.y * size.z) + (size.x * size.z)) * 2.0f;
	}
};

class Sphere
{
public:
	Vec3 centre;
	float radius;
	void init(Vec3& _centre, float _radius)
	{
		centre = _centre;
		radius = _radius;
	}
	// Add code here
	bool rayIntersect(Ray& r, float& t)
	{
		Vec3 oc = r.o - centre;
		float a = Dot(r.dir, r.dir);
		float b = 2.0f * Dot(oc, r.dir);
		float c = Dot(oc, oc) - radius * radius;
		float discriminant = b * b - 4 * a * c;
		if (discriminant < 0)
			return false;
		else
		{
			float sqrtDisc = sqrtf(discriminant);
			float t0 = (-b - sqrtDisc) / (2.0f * a);
			float t1 = (-b + sqrtDisc) / (2.0f * a);
			t = (t0 > 1e-4f) ? t0 : ((t1 > 1e-4f) ? t1 : FLT_MAX);
			return t < FLT_MAX;
		}
		return false;
	}
};

struct IntersectionData
{
	unsigned int ID;
	float t;
	float alpha;
	float beta;
	float gamma;
};

#define MAXNODE_TRIANGLES 8
#define TRAVERSE_COST 1.0f
#define TRIANGLE_COST 2.0f
#define BUILD_BINS 32

class BVHNode
{
public:
	AABB bounds;
	BVHNode* r;
	BVHNode* l;

	// Leaf data in global flattened triangle list
	unsigned int offset;
	unsigned char num;

	BVHNode()
	{
		r = NULL;
		l = NULL;
		offset = 0;
		num = 0;
	}

	~BVHNode()
	{
		delete l;
		delete r;
		l = NULL;
		r = NULL;
	}

	// SAH BVH build: reads inputTriangles and writes leaf triangles into outputTriangles
	void build(std::vector<Triangle>& inputTriangles, std::vector<Triangle>& outputTriangles)
	{
		bounds.reset();
		for (int i = 0; i < (int)inputTriangles.size(); i++)
		{
			bounds.extend(inputTriangles[i].vertices[0].p);
			bounds.extend(inputTriangles[i].vertices[1].p);
			bounds.extend(inputTriangles[i].vertices[2].p);
		}

		auto toLeaf = [&]()
		{
			offset = (unsigned int)outputTriangles.size();
			num = (unsigned char)inputTriangles.size();
			for (int i = 0; i < (int)inputTriangles.size(); i++)
			{
				outputTriangles.push_back(inputTriangles[i]);
			}
			l = NULL;
			r = NULL;
		};

		if (inputTriangles.empty())
		{
			toLeaf();
			return;
		}

		if ((int)inputTriangles.size() <= MAXNODE_TRIANGLES)
		{
			toLeaf();
			return;
		}

		AABB centroidBounds;
		centroidBounds.reset();
		for (int i = 0; i < (int)inputTriangles.size(); i++)
		{
			centroidBounds.extend(inputTriangles[i].centre());
		}

		Vec3 centroidExtent = centroidBounds.max - centroidBounds.min;
		if (centroidExtent.x < 1e-6f && centroidExtent.y < 1e-6f && centroidExtent.z < 1e-6f)
		{
			toLeaf();
			return;
		}

		float parentArea = bounds.area();
		if (parentArea <= 0.0f)
		{
			toLeaf();
			return;
		}

		auto axisValue = [](const Vec3& p, int axis) -> float
		{
			return (axis == 0) ? p.x : ((axis == 1) ? p.y : p.z);
		};

		struct SAHBin
		{
			AABB b;
			int count;
			SAHBin()
			{
				b.reset();
				count = 0;
			}
		};

		float bestCost = FLT_MAX;
		int bestAxis = -1;
		int bestSplit = -1;

		for (int axis = 0; axis < 3; axis++)
		{
			float cmin = axisValue(centroidBounds.min, axis);
			float cmax = axisValue(centroidBounds.max, axis);
			float extent = cmax - cmin;
			if (extent <= 1e-6f)
			{
				continue;
			}

			SAHBin bins[BUILD_BINS];

			for (int i = 0; i < (int)inputTriangles.size(); i++)
			{
				const Triangle& tri = inputTriangles[i];
				float c = axisValue(tri.centre(), axis);
				int idx = (int)(((c - cmin) / extent) * (float)BUILD_BINS);
				if (idx < 0) idx = 0;
				if (idx >= BUILD_BINS) idx = BUILD_BINS - 1;

				bins[idx].count++;
				bins[idx].b.extend(tri.vertices[0].p);
				bins[idx].b.extend(tri.vertices[1].p);
				bins[idx].b.extend(tri.vertices[2].p);
			}

			AABB leftBounds[BUILD_BINS - 1];
			AABB rightBounds[BUILD_BINS - 1];
			int leftCount[BUILD_BINS - 1];
			int rightCount[BUILD_BINS - 1];

			AABB runningLeft;
			runningLeft.reset();
			int runningLeftCount = 0;
			for (int i = 0; i < BUILD_BINS - 1; i++)
			{
				runningLeftCount += bins[i].count;
				if (bins[i].count > 0)
				{
					runningLeft.extend(bins[i].b.min);
					runningLeft.extend(bins[i].b.max);
				}
				leftCount[i] = runningLeftCount;
				leftBounds[i] = runningLeft;
			}

			AABB runningRight;
			runningRight.reset();
			int runningRightCount = 0;
			for (int i = BUILD_BINS - 1; i > 0; i--)
			{
				runningRightCount += bins[i].count;
				if (bins[i].count > 0)
				{
					runningRight.extend(bins[i].b.min);
					runningRight.extend(bins[i].b.max);
				}
				rightCount[i - 1] = runningRightCount;
				rightBounds[i - 1] = runningRight;
			}

			for (int i = 0; i < BUILD_BINS - 1; i++)
			{
				if (leftCount[i] == 0 || rightCount[i] == 0)
				{
					continue;
				}

				float la = leftBounds[i].area();
				float ra = rightBounds[i].area();

				float cost = TRAVERSE_COST
					+ ((la * (float)leftCount[i] + ra * (float)rightCount[i]) / parentArea) * TRIANGLE_COST;

				if (cost < bestCost)
				{
					bestCost = cost;
					bestAxis = axis;
					bestSplit = i;
				}
			}
		}

		float leafCost = TRIANGLE_COST * (float)inputTriangles.size();
		if (bestAxis == -1 || bestCost >= leafCost)
		{
			toLeaf();
			return;
		}

		float splitMin = axisValue(centroidBounds.min, bestAxis);
		float splitMax = axisValue(centroidBounds.max, bestAxis);
		float splitExtent = splitMax - splitMin;
		float splitPos = splitMin + splitExtent * ((float)(bestSplit + 1) / (float)BUILD_BINS);

		std::vector<Triangle> leftTriangles;
		std::vector<Triangle> rightTriangles;
		leftTriangles.reserve(inputTriangles.size());
		rightTriangles.reserve(inputTriangles.size());

		for (int i = 0; i < (int)inputTriangles.size(); i++)
		{
			float c = axisValue(inputTriangles[i].centre(), bestAxis);
			if (c < splitPos)
			{
				leftTriangles.push_back(inputTriangles[i]);
			} else
			{
				rightTriangles.push_back(inputTriangles[i]);
			}
		}

		// Degenerate split fallback: median split on best axis
		if (leftTriangles.empty() || rightTriangles.empty())
		{
			std::sort(inputTriangles.begin(), inputTriangles.end(), [&](const Triangle& a, const Triangle& b)
			{
				return axisValue(a.centre(), bestAxis) < axisValue(b.centre(), bestAxis);
			});

			int mid = (int)inputTriangles.size() / 2;
			leftTriangles.assign(inputTriangles.begin(), inputTriangles.begin() + mid);
			rightTriangles.assign(inputTriangles.begin() + mid, inputTriangles.end());

			if (leftTriangles.empty() || rightTriangles.empty())
			{
				toLeaf();
				return;
			}
		}

		offset = 0;
		num = 0;
		l = new BVHNode();
		r = new BVHNode();
		l->build(leftTriangles, outputTriangles);
		r->build(rightTriangles, outputTriangles);
	}

	void traverse(const Ray& ray, const std::vector<Triangle>& triangles, IntersectionData& intersection)
	{
		float nodeT;
		if (!bounds.rayAABB(ray, nodeT))
		{
			return;
		}
		if (nodeT > intersection.t)
		{
			return;
		}

		if (l == NULL && r == NULL)
		{
			for (int i = 0; i < (int)num; i++)
			{
				unsigned int triID = offset + (unsigned int)i;
				float t;
				float u;
				float v;
				if (triangles[triID].rayIntersect(ray, t, u, v))
				{
					if (t < intersection.t)
					{
						intersection.t = t;
						intersection.ID = triID;
						intersection.alpha = u;
						intersection.beta = v;
						intersection.gamma = 1.0f - (u + v);
					}
				}
			}
			return;
		}

		float tl = FLT_MAX;
		float tr = FLT_MAX;
		bool hitL = (l != NULL) && l->bounds.rayAABB(ray, tl) && (tl <= intersection.t);
		bool hitR = (r != NULL) && r->bounds.rayAABB(ray, tr) && (tr <= intersection.t);

		if (hitL && hitR)
		{
			if (tl < tr)
			{
				l->traverse(ray, triangles, intersection);
				if (tr <= intersection.t)
				{
					r->traverse(ray, triangles, intersection);
				}
			} else
			{
				r->traverse(ray, triangles, intersection);
				if (tl <= intersection.t)
				{
					l->traverse(ray, triangles, intersection);
				}
			}
		} else if (hitL)
		{
			l->traverse(ray, triangles, intersection);
		} else if (hitR)
		{
			r->traverse(ray, triangles, intersection);
		}
	}

	IntersectionData traverse(const Ray& ray, const std::vector<Triangle>& triangles)
	{
		IntersectionData intersection;
		intersection.t = FLT_MAX;
		traverse(ray, triangles, intersection);
		return intersection;
	}

	bool traverseVisible(const Ray& ray, const std::vector<Triangle>& triangles, const float maxT)
	{
		float nodeT;
		if (!bounds.rayAABB(ray, nodeT))
		{
			return true;
		}
		if (nodeT > maxT)
		{
			return true;
		}

		if (l == NULL && r == NULL)
		{
			for (int i = 0; i < (int)num; i++)
			{
				float t;
				float u;
				float v;
				if (triangles[offset + (unsigned int)i].rayIntersect(ray, t, u, v) && t < maxT)
				{
					return false;
				}
			}
			return true;
		}

		float tl = FLT_MAX;
		float tr = FLT_MAX;
		bool hitL = (l != NULL) && l->bounds.rayAABB(ray, tl) && (tl <= maxT);
		bool hitR = (r != NULL) && r->bounds.rayAABB(ray, tr) && (tr <= maxT);

		if (hitL && hitR)
		{
			if (tl < tr)
			{
				if (!l->traverseVisible(ray, triangles, maxT))
				{
					return false;
				}
				return r->traverseVisible(ray, triangles, maxT);
			} else
			{
				if (!r->traverseVisible(ray, triangles, maxT))
				{
					return false;
				}
				return l->traverseVisible(ray, triangles, maxT);
			}
		}
		if (hitL)
		{
			return l->traverseVisible(ray, triangles, maxT);
		}
		if (hitR)
		{
			return r->traverseVisible(ray, triangles, maxT);
		}
		return true;
	}
};

#include "GEMLoader.h"
#include "Renderer.h"
#include "SceneLoader.h"
#define NOMINMAX
#include "GamesEngineeringBase.h"
#include <unordered_map>

void runTests()
{
	std::cout << "--- Running Geometry Tests ---" << std::endl;

	// 1. 测试平面 (Plane)
	{
		Plane p;
		Vec3 n(0, 1, 0);
		p.init(n, 0); // y=0 的平面
		float t;
		Ray r(Vec3(0, 10, 0), Vec3(0, -1, 0));
		if (p.rayIntersect(r, t) && std::abs(t - 10.0f) < 1e-4)
			std::cout << "[Plane] Basic intersection: PASSED" << std::endl;
		else
			std::cerr << "[Plane] Basic intersection: FAILED" << std::endl;
	}

	// 2. 测试三角形 (Triangle - Möller–Trumbore)
	{
		Triangle tri;
		Vertex v0, v1, v2;
		v0.p = Vec3(-1, 0, -5);
		v1.p = Vec3( 1, 0, -5);
		v2.p = Vec3( 0, 1, -5);
		// 初始化三角形（会自动计算新的 e1, e2）
		tri.init(v0, v1, v2, 0);

		float t, u, v;

		// 测试：射向三角形中心
		Ray r1(Vec3(0, 0.3f, 0), Vec3(0, 0, -1));
		if (tri.rayIntersect(r1, t, u, v))
		{
			std::cout << "[Triangle] Hit center: PASSED (t=" << t << ", u=" << u << ", v=" << v << ")" << std::endl;
		}
		else
		{
			std::cerr << "[Triangle] Hit center: FAILED" << std::endl;
		}

		// 测试：射向三角形外部
		Ray r2(Vec3(10, 10, 0), Vec3(0, 0, -1));
		if (!tri.rayIntersect(r2, t, u, v))
		{
			std::cout << "[Triangle] Miss outside: PASSED" << std::endl;
		}
		else
		{
			std::cerr << "[Triangle] Miss outside: FAILED" << std::endl;
		}

		// 测试：平行光线
		Ray r3(Vec3(0, 0, 0), Vec3(1, 0, 0));
		if (!tri.rayIntersect(r3, t, u, v))
		{
			std::cout << "[Triangle] Parallel ray: PASSED" << std::endl;
		}
		else
		{
			std::cerr << "[Triangle] Parallel ray: FAILED" << std::endl;
		}
	}

	std::cout << "--- Tests Completed ---" << std::endl;
}

int main(int argc, char *argv[])
{
	// Add call to tests if required
	runTests();
	
	// Initialize default parameters
	std::string sceneName = "cornell-box";
	std::string filename = "GI.hdr";
	unsigned int SPP = 8192;

	if (argc > 1)
	{
		std::unordered_map<std::string, std::string> args;
		for (int i = 1; i < argc; ++i)
		{
			std::string arg = argv[i];
			if (!arg.empty() && arg[0] == '-')
			{
				std::string argName = arg;
				if (i + 1 < argc)
				{
					std::string argValue = argv[++i];
					args[argName] = argValue;
				} else
				{
					std::cerr << "Error: Missing value for argument '" << arg << "'\n";
				}
			} else
			{
				std::cerr << "Warning: Ignoring unexpected argument '" << arg << "'\n";
			}
		}
		for (const auto& pair : args)
		{
			if (pair.first == "-scene")
			{
				sceneName = pair.second;
			}
			if (pair.first == "-outputFilename")
			{
				filename = pair.second;
			}
			if (pair.first == "-SPP")
			{
				SPP = stoi(pair.second);
			}
		}
	}
	Scene* scene = loadScene(sceneName);
	GamesEngineeringBase::Window canvas;
	canvas.create((unsigned int)scene->camera.width, (unsigned int)scene->camera.height, "Tracer", false);
	RayTracer rt;
	rt.init(scene, &canvas);
	bool running = true;
	GamesEngineeringBase::Timer timer;
	while (running)
	{
		canvas.checkInput();
		canvas.clear();
		if (canvas.keyPressed(VK_ESCAPE))
		{
			break;
		}
		if (canvas.keyPressed('W'))
		{
			viewcamera.forward();
			rt.clear();
		}
		if (canvas.keyPressed('S'))
		{
			viewcamera.back();
			rt.clear();
		}
		if (canvas.keyPressed('A'))
		{
			viewcamera.left();
			rt.clear();
		}
		if (canvas.keyPressed('D'))
		{
			viewcamera.right();
			rt.clear();
		}
		if (canvas.keyPressed('E'))
		{
			viewcamera.flyUp();
			rt.clear();
		}
		if (canvas.keyPressed('Q'))
		{
			viewcamera.flyDown();
			rt.clear();
		}
		// Time how long a render call takes
		timer.reset();
		rt.render();
		float t = timer.dt();
		// Write
		std::cout << t << std::endl;
		if (canvas.keyPressed('P'))
		{
			rt.saveHDR(filename);
		}
		if (canvas.keyPressed('L'))
		{
			size_t pos = filename.find_last_of('.');
			std::string ldrFilename = filename.substr(0, pos) + ".png";
			rt.savePNG(ldrFilename);
		}
		if (SPP == rt.getSPP())
		{
			rt.saveHDR(filename);
			break;
		}
		canvas.present();
	}
	return 0;
}
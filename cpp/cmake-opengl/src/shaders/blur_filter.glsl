#version 430

layout(local_size_x = 4, local_size_y = 1, local_size_z = 1) in;

layout(std430, binding = 0) buffer InputA {
	float arr1[];
};

layout(std430, binding = 1) buffer InputB {
	float arr2[];
};

layout(std430, binding = 2) buffer OutputC {
	float arr3[];
};

void main() {
	uint idx = gl_GlobalInvocationID.x;
	arr3[idx] = arr1[idx] + arr2[idx]; 
}


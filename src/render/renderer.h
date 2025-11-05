#pragma once

#include <render/vertex.h>
#include <shapes/triangle.h>
#include <noncopyable.h>
#include <types.h>
#include <SDL3/SDL.h>

namespace gameoff
{
    class Renderer : public NonCopyable
    {
    public:
        Renderer();
        ~Renderer();

        void AddTriangle(const Triangle& triangle) { m_Triangles.push_back(triangle); };

        void Prepare(SDL_GPUCommandBuffer* commandBuffer);
        void Render(SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* renderPass);

    private:
        SDL_GPUShader* LoadShader(SDL_GPUDevice* device, const char* shaderFilename, u32 samplerCount, u32 uniformBufferCount, u32 storageBufferCount, u32 storageTextureCount);
        void TransferTriangles(SDL_GPUCommandBuffer* commandBuffer);
        void TransferPoint(const SDL_FPoint& point, Vertex& vertex);
        void TransferColor(const SDL_Color& color, Vertex& vertex);

        std::vector<Triangle> m_Triangles;
        SDL_GPUBuffer* m_VertexBuffer = nullptr;
        SDL_GPUTransferBuffer* m_TransferBuffer = nullptr;
        SDL_GPUGraphicsPipeline* m_GraphicsPipeline = nullptr;
        u32 m_CurrentVertexCount = 0;
    };
}
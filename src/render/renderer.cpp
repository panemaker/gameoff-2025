#include <render/renderer.h>

#include <render/vertex.h>
#include <app.h>

namespace gameoff
{
    Renderer::Renderer()
    {
        SDL_GPUDevice* device = App::Instance().m_GpuDevice;
        SDL_Window* window = App::Instance().m_Window;

        // Create the shaders
        SDL_GPUShader* vertShader = LoadShader(
            device,                 // Device
            "PositionColor.vert",   // Shader filename
            0,                      // Sampler count
            0,                      // Uniform buffer count
            0,                      // Storage buffer count
            0                       // Storage texture count
        );

        SDL_GPUShader* fragShader = LoadShader(
            device,                 // Device
            "SolidColor.frag",      // Shader filename
            0,                      // Sampler count
            0,                      // Uniform buffer count
            0,                      // Storage buffer count
            0                       // Storage texture count
        );

        constexpr u32 maxVertexCount = 1000;

        SDL_GPUBufferCreateInfo bufferInfo{};
        bufferInfo.size = sizeof(Vertex) * maxVertexCount;
        bufferInfo.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        m_VertexBuffer = SDL_CreateGPUBuffer(device, &bufferInfo);

        // create a transfer buffer to upload to the vertex buffer
        SDL_GPUTransferBufferCreateInfo transferInfo{};
        transferInfo.size = sizeof(Vertex) * maxVertexCount;
        transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        m_TransferBuffer = SDL_CreateGPUTransferBuffer(device, &transferInfo);

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo{};
        // bind shaders
        pipelineInfo.vertex_shader = vertShader;
        pipelineInfo.fragment_shader = fragShader;
        // draw triangles
        pipelineInfo.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;

        // describe the vertex buffers
        SDL_GPUVertexBufferDescription vertexBufferDesctiptions[1];
        vertexBufferDesctiptions[0].slot = 0;
        vertexBufferDesctiptions[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        vertexBufferDesctiptions[0].instance_step_rate = 0;
        vertexBufferDesctiptions[0].pitch = sizeof(Vertex);

        pipelineInfo.vertex_input_state.num_vertex_buffers = 1;
        pipelineInfo.vertex_input_state.vertex_buffer_descriptions = vertexBufferDesctiptions;

        // describe the vertex attribute
        SDL_GPUVertexAttribute vertexAttributes[2];

        // a_position
        vertexAttributes[0].buffer_slot = 0; // fetch data from the buffer at slot 0
        vertexAttributes[0].location = 0; // layout (location = 0) in shader
        vertexAttributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3; //vec3
        vertexAttributes[0].offset = 0; // start from the first byte from current buffer position

        // a_color
        vertexAttributes[1].buffer_slot = 0; // use buffer at slot 0
        vertexAttributes[1].location = 1; // layout (location = 1) in shader
        vertexAttributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM; //vec4
        vertexAttributes[1].offset = sizeof(float) * 3; // 4th float from current buffer position

        pipelineInfo.vertex_input_state.num_vertex_attributes = 2;
        pipelineInfo.vertex_input_state.vertex_attributes = vertexAttributes;

        // describe the color target
        SDL_GPUColorTargetDescription colorTargetDescriptions[1];
        colorTargetDescriptions[0] = {};
        colorTargetDescriptions[0].format = SDL_GetGPUSwapchainTextureFormat(device, window);

        pipelineInfo.target_info.num_color_targets = 1;
        pipelineInfo.target_info.color_target_descriptions = colorTargetDescriptions;

        // Create the sprite render pipeline
        m_GraphicsPipeline = SDL_CreateGPUGraphicsPipeline(device, &pipelineInfo);

        SDL_ReleaseGPUShader(device, vertShader);
        SDL_ReleaseGPUShader(device, fragShader);
    }

    Renderer::~Renderer()
    {
        SDL_GPUDevice* device = App::Instance().m_GpuDevice;

        SDL_ReleaseGPUTransferBuffer(device, m_TransferBuffer);
        SDL_ReleaseGPUGraphicsPipeline(device, m_GraphicsPipeline);
        SDL_ReleaseGPUBuffer(device, m_VertexBuffer);
    }

    void Renderer::Prepare(SDL_GPUCommandBuffer* commandBuffer)
    {
        TransferTriangles(commandBuffer);
    }

    void Renderer::Render(SDL_GPUCommandBuffer* commandBuffer, SDL_GPURenderPass* renderPass)
    {
        // bind the pipeline
        SDL_BindGPUGraphicsPipeline(renderPass, m_GraphicsPipeline);

        // bind the vertex buffer
        SDL_GPUBufferBinding bufferBindings[1];
        bufferBindings[0].buffer = m_VertexBuffer; // index 0 is slot 0 in this example
        bufferBindings[0].offset = 0; // start from the first byte

        SDL_BindGPUVertexBuffers(renderPass, 0, bufferBindings, 1); // bind one buffer starting from slot 0

        // issue a draw call
        Uint32 instances = 1;
        SDL_DrawGPUPrimitives(renderPass, m_CurrentVertexCount, instances, 0, 0);

        m_Triangles.clear();
        m_CurrentVertexCount = 0;
    }

    SDL_GPUShader* Renderer::LoadShader(SDL_GPUDevice* device, const char* shaderFilename, u32 samplerCount, u32 uniformBufferCount, u32 storageBufferCount, u32 storageTextureCount)
    {
        // Auto-detect the shader stage from the file name for convenience
        SDL_GPUShaderStage stage;
        if (SDL_strstr(shaderFilename, ".vert"))
        {
            stage = SDL_GPU_SHADERSTAGE_VERTEX;
        }
        else if (SDL_strstr(shaderFilename, ".frag"))
        {
            stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
        }
        else
        {
            SDL_Log("Invalid shader stage!");
            return NULL;
        }

        char fullPath[256];
        SDL_GPUShaderFormat backendFormats = SDL_GetGPUShaderFormats(device);
        SDL_GPUShaderFormat format = SDL_GPU_SHADERFORMAT_INVALID;
        const char* entrypoint;

        if (backendFormats & SDL_GPU_SHADERFORMAT_SPIRV)
        {
            SDL_snprintf(fullPath, sizeof(fullPath), "%sshaders/SPIRV/%s.spv", SDL_GetBasePath(), shaderFilename);
            format = SDL_GPU_SHADERFORMAT_SPIRV;
            entrypoint = "main";
        }
        else if (backendFormats & SDL_GPU_SHADERFORMAT_MSL)
        {
            SDL_snprintf(fullPath, sizeof(fullPath), "%sshaders/MSL/%s.msl", SDL_GetBasePath(), shaderFilename);
            format = SDL_GPU_SHADERFORMAT_MSL;
            entrypoint = "main0";
        }
        else if (backendFormats & SDL_GPU_SHADERFORMAT_DXIL)
        {
            SDL_snprintf(fullPath, sizeof(fullPath), "%sshaders/DXIL/%s.dxil", SDL_GetBasePath(), shaderFilename);
            format = SDL_GPU_SHADERFORMAT_DXIL;
            entrypoint = "main";
        }
        else 
        {
            SDL_Log("%s", "Unrecognized backend shader format!");
            return NULL;
        }

        size_t codeSize;
        void* code = SDL_LoadFile(fullPath, &codeSize);
        if (code == NULL)
        {
            SDL_Log("Failed to load shader from disk! %s", fullPath);
            return NULL;
        }

        SDL_GPUShaderCreateInfo shaderInfo{};
        shaderInfo.code = reinterpret_cast<const Uint8*>(code);
        shaderInfo.code_size = codeSize;
        shaderInfo.entrypoint = entrypoint;
        shaderInfo.format = format;
        shaderInfo.stage = stage;
        shaderInfo.num_samplers = samplerCount;
        shaderInfo.num_uniform_buffers = uniformBufferCount;
        shaderInfo.num_storage_buffers = storageBufferCount;
        shaderInfo.num_storage_textures = storageTextureCount;

        SDL_GPUShader* shader = SDL_CreateGPUShader(device, &shaderInfo);
        if (shader == NULL)
        {
            SDL_Log("Failed to create shader!");
            SDL_free(code);
            return NULL;
        }

        SDL_free(code);
        return shader;
    }

    void Renderer::TransferTriangles(SDL_GPUCommandBuffer* commandBuffer)
    {
        SDL_GPUDevice* device = App::Instance().m_GpuDevice;

        // map the transfer buffer to a pointer
        bool cycle = true;
        Vertex* data = (Vertex*)SDL_MapGPUTransferBuffer(device, m_TransferBuffer, cycle);

        for (Triangle& triangle : m_Triangles)
        {
            for (u32 i = 0; i < triangle.m_Points.size(); i++)
            {
                Vertex& vertex = data[m_CurrentVertexCount + i];
                TransferPoint(triangle.m_Points[i], vertex);
                TransferColor(triangle.m_Color, vertex);
            }
            m_CurrentVertexCount += 3; // each triangle is 3 vertices
        }

        // unmap the pointer when you are done updating the transfer buffer
        SDL_UnmapGPUTransferBuffer(device, m_TransferBuffer);

        // where is the data
        SDL_GPUTransferBufferLocation location{};
        location.transfer_buffer = m_TransferBuffer;
        location.offset = 0; // start from the beginning

        // where to upload the data
        SDL_GPUBufferRegion region{};
        region.buffer = m_VertexBuffer;
        region.size = sizeof(Vertex) * m_CurrentVertexCount; // size of the data in bytes
        region.offset = 0; // begin writing from the first vertex

        // upload the data
        SDL_GPUCopyPass* copyPass = SDL_BeginGPUCopyPass(commandBuffer);
        SDL_UploadToGPUBuffer(copyPass, &location, &region, false);
        SDL_EndGPUCopyPass(copyPass);
    }

    void Renderer::TransferPoint(const SDL_FPoint& point, Vertex& vertex)
    {
        vertex.x = point.x;
        vertex.y = point.y;
        vertex.z = 0.f;
    }

    void Renderer::TransferColor(const SDL_Color& color, Vertex& vertex)
    {
        vertex.r = color.r;
        vertex.g = color.g;
        vertex.b = color.b;
        vertex.a = color.a;
    }

}
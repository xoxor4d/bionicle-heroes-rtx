#pragma once

namespace shared::common
{
	// vertex element info
	struct VertexElementInfo
	{
		BYTE usage;        // D3DDECLUSAGE
		BYTE usage_index;
		BYTE type;         // D3DDECLTYPE
		WORD offset;
		
		std::string usage_string() const
		{
			static const char* usage_names[] = {
				"POSITION", "BLENDWEIGHT", "BLENDINDICES", "NORMAL", "PSIZE",
				"TEXCOORD", "TANGENT", "BINORMAL", "TESSFACTOR", "POSITIONT",
				"COLOR", "FOG", "DEPTH", "SAMPLE"
			};

			if (usage < sizeof(usage_names) / sizeof(usage_names[0])) {
				return std::format("{}[{}]", usage_names[usage], usage_index);
			}

			return std::format("UNKNOWN[{}]", usage_index);
		}
		
		std::string type_string() const
		{
			static const char* type_names[] = 
			{
				"FLOAT1", "FLOAT2", "FLOAT3", "FLOAT4", "D3DCOLOR", "UBYTE4",
				"SHORT2", "SHORT4", "UBYTE4N", "SHORT2N", "SHORT4N", "USHORT2N",
				"USHORT4N", "UDEC3", "DEC3N", "FLOAT16_2", "FLOAT16_4", "UNUSED"
			};
			if (type < sizeof(type_names) / sizeof(type_names[0])) {
				return type_names[type];
			}
			return "UNKNOWN";
		}
	};

	// shader cache and whitelist manager
	class ShaderCache
	{
	public:
		ShaderCache() = default;

		// get or compute shader hash
		uint32_t get_shader_hash(IDirect3DVertexShader9* shader)
		{
			if (!shader) {
				return 0;
			}

			// check cache
			if (const auto it = shader_hash_cache_.find(shader); it != shader_hash_cache_.end()) {
				return it->second;
			}

			// get bytecode
			UINT bytecode_size = 0;
			shader->GetFunction(nullptr, &bytecode_size);

			std::vector<BYTE> bytecode(bytecode_size);
			shader->GetFunction(bytecode.data(), &bytecode_size);

			// compute and cache hash
			const uint32_t hash = shared::utils::data_hash32(bytecode.data(), bytecode_size);
			shader_hash_cache_[shader] = hash;

#if DEBUG
			// log shaders
			static std::set<uint32_t> seen_hashes;
			if (seen_hashes.insert(hash).second) {
				printf("New shader hash: 0x%08X\n", hash);
			}
#endif

			return hash;
		}

		// check if shader is whitelisted
		bool is_shader_whitelisted(IDirect3DVertexShader9* shader)
		{
			const uint32_t hash = get_shader_hash(shader);
			return hash != 0 && shader_whitelist_.contains(hash);
		}

		// clear cache
		void clear_cache() {
			shader_hash_cache_.clear();
		}

	// add hash to whitelist
	void add_to_whitelist(uint32_t hash) {
		shader_whitelist_.insert(hash);
	}

	// associate vertex declaration with shader hash
	void record_vertex_decl(IDirect3DVertexShader9* shader, IDirect3DVertexDeclaration9* decl)
	{
		if (!shader || !decl) {
			return;
		}

		const uint32_t hash = get_shader_hash(shader);
		if (hash == 0) {
			return;
		}

		// check if we already have this shader hash
		if (shader_vertex_decls_.contains(hash)) {
			return;
		}

		// get declaration elements
		UINT num_elements = 0;
		decl->GetDeclaration(nullptr, &num_elements);

		std::vector<D3DVERTEXELEMENT9> elements(num_elements);
		decl->GetDeclaration(elements.data(), &num_elements);

		// convert to our format (skip the D3DDECL_END marker)
		std::vector<VertexElementInfo> vertex_info;
		for (UINT i = 0; i < num_elements - 1; ++i) 
		{
			const auto& elem = elements[i];
			if (elem.Type != D3DDECLTYPE_UNUSED) 
			{
				VertexElementInfo info;
				info.usage = static_cast<BYTE>(elem.Usage);
				info.usage_index = static_cast<BYTE>(elem.UsageIndex);
				info.type = static_cast<BYTE>(elem.Type);
				info.offset = elem.Offset;
				vertex_info.push_back(info);
			}
		}

		// store and log
		shader_vertex_decls_[hash] = std::move(vertex_info);
		
#if DEBUG
		printf("Shader 0x%08X vertex declaration:\n", hash);
		for (const auto& info : shader_vertex_decls_[hash]) 
		{
			printf("  [Offset %3d] %s (%s)\n", 
				info.offset, 
				info.usage_string().c_str(), 
				info.type_string().c_str());
		}
#endif
	}

	// get vertex declaration for a shader hash
	const std::vector<VertexElementInfo>* get_vertex_decl(uint32_t hash) const
	{
		if (const auto it = shader_vertex_decls_.find(hash); it != shader_vertex_decls_.end()) {
			return &it->second;
		}
		return nullptr;
	}

	// get all known shader hashes
	std::vector<uint32_t> get_all_shader_hashes() const
	{
		std::vector<uint32_t> hashes;
		hashes.reserve(shader_vertex_decls_.size());

		for (const auto& [hash, _] : shader_vertex_decls_) {
			hashes.push_back(hash);
		}

		return hashes;
	}

	// check if vertex declaration should be ignored based on criteria
	// returns true if drawcall should be SKIPPED
	bool should_ignore_vertex_decl(uint32_t shader_hash, bool allow_normal = false, bool allow_skinned = false) const
	{
		const auto* decl = get_vertex_decl(shader_hash);
		if (!decl) {
			return false; // unknown decl, don't skip
		}

		for (const auto& elem : *decl) 
		{
			// ignore if has BLENDWEIGHT (usage = 1)
			if (elem.usage == 1 && !allow_skinned) { // D3DDECLUSAGE_BLENDWEIGHT
				return true;
			}

			// ignore if has BLENDINDICES (usage = 2)
			if (elem.usage == 2 && !allow_skinned) { // D3DDECLUSAGE_BLENDINDICES
				return true;
			}

			// ignore if NORMAL (usage = 3) is NOT FLOAT3 (type = 2)
			if (elem.usage == 3) // D3DDECLUSAGE_NORMAL
			{
				if (elem.type != 2 && !allow_normal) { // D3DDECLTYPE_FLOAT3
					return true;
				}
			}
		}

		return false; // passed all checks, don't skip
	}

private:
	std::unordered_map<IDirect3DVertexShader9*, uint32_t> shader_hash_cache_;
	std::set<uint32_t> shader_whitelist_ = {};
	std::unordered_map<uint32_t, std::vector<VertexElementInfo>> shader_vertex_decls_;
	};

	// global instance
	inline ShaderCache g_shader_cache;
}

local M = {}

local BinaryStream = require("nvim-glsl.BinaryStream")

--- The configuration options
--- @class Options
--- @field debounce_ms? number
--- @field target_env? 'vulkan1.0'|'vulkan1.1'|'vulkan1.2'|'vulkan1.3'|'vulkan1.4'
--- @field relative_include_dirs? string[]
--- @field system_include_dirs? string[]
--- @field defines? string[]
--- @field implicit_extensions? string[]
--- @field preamble? string
--- @field stage_defines? table I don't feel like actually documenting the type of this right now

--- @type Options
local DEFAULT_OPTIONS = {
	debounce_ms = 200,
	target_env = "vulkan1.2",
	relative_include_dirs = {},
	system_include_dirs = {},
	defines = {},
	implicit_extensions = { "GL_GOOGLE_include_directive" },
	preamble = "",
	stage_defines = {
		vert = { "SHADER_STAGE_VERTEX" },
		tesc = { "SHADER_STAGE_TESSELLATION_CONTROL" },
		tese = { "SHADER_STAGE_TESSELLATION_EVALUATION" },
		geom = { "SHADER_STAGE_GEOMETRY" },
		frag = { "SHADER_STAGE_FRAGMENT" },
		comp = { "SHADER_STAGE_COMPUTE" },
		rgen = { "SHADER_STAGE_RAYGEN" },
		rint = { "SHADER_STAGE_INTERSECTION" },
		rahit = { "SHADER_STAGE_ANY_HIT" },
		rchit = { "SHADER_STAGE_CLOSEST_HIT" },
		rmiss = { "SHADER_STAGE_MISS" },
		rcall = { "SHADER_STAGE_CALLABLE" },
		task = { "SHADER_STAGE_TASK" },
		mesh = { "SHADER_STAGE_MESH" },
	},
}

--- @param options? Options
local function getOptionsAsBinary(options)
	local binaryStream = BinaryStream.new()

	if options == nil then
		return getOptionsAsBinary(DEFAULT_OPTIONS)
	end

	binaryStream:append(options.debounce_ms, DEFAULT_OPTIONS.debounce_ms)

	if
		options.target_env ~= nil
		and not (
			options.target_env == "vulkan1.0"
			or options.target_env == "vulkan1.1"
			or options.target_env == "vulkan1.2"
			or options.target_env == "vulkan1.3"
			or options.target_env == "vulkan1.4"
		)
	then
		-- TODO: Log warning
		binaryStream:append(DEFAULT_OPTIONS.target_env)
	else
		binaryStream:append(options.target_env, DEFAULT_OPTIONS.target_env)
	end

	binaryStream:appendArray(options.relative_include_dirs, DEFAULT_OPTIONS.relative_include_dirs)
	binaryStream:appendArray(options.system_include_dirs, DEFAULT_OPTIONS.system_include_dirs)
	binaryStream:appendArray(options.defines, DEFAULT_OPTIONS.defines)
	binaryStream:appendArray(options.implicit_extensions, DEFAULT_OPTIONS.implicit_extensions)
	binaryStream:append(options.preamble, DEFAULT_OPTIONS.preamble)

	if options.stage_defines == nil then
		options.stage_defines = DEFAULT_OPTIONS.stage_defines
	end
	binaryStream:appendArray(options.stage_defines.vert, DEFAULT_OPTIONS.stage_defines.vert)
	binaryStream:appendArray(options.stage_defines.tesc, DEFAULT_OPTIONS.stage_defines.tesc)
	binaryStream:appendArray(options.stage_defines.tese, DEFAULT_OPTIONS.stage_defines.tese)
	binaryStream:appendArray(options.stage_defines.geom, DEFAULT_OPTIONS.stage_defines.geom)
	binaryStream:appendArray(options.stage_defines.frag, DEFAULT_OPTIONS.stage_defines.frag)
	binaryStream:appendArray(options.stage_defines.comp, DEFAULT_OPTIONS.stage_defines.comp)
	binaryStream:appendArray(options.stage_defines.rgen, DEFAULT_OPTIONS.stage_defines.rgen)
	binaryStream:appendArray(options.stage_defines.rint, DEFAULT_OPTIONS.stage_defines.rint)
	binaryStream:appendArray(options.stage_defines.rahit, DEFAULT_OPTIONS.stage_defines.rahit)
	binaryStream:appendArray(options.stage_defines.rchit, DEFAULT_OPTIONS.stage_defines.rchit)
	binaryStream:appendArray(options.stage_defines.rmiss, DEFAULT_OPTIONS.stage_defines.rmiss)
	binaryStream:appendArray(options.stage_defines.rcall, DEFAULT_OPTIONS.stage_defines.rcall)
	binaryStream:appendArray(options.stage_defines.task, DEFAULT_OPTIONS.stage_defines.task)
	binaryStream:appendArray(options.stage_defines.mesh, DEFAULT_OPTIONS.stage_defines.mesh)

	return binaryStream
end

--- @param opts? Options See `:help nvim-glsl-config` for documentation
function M.setup(opts)
	local optionsBinaryStream = getOptionsAsBinary(opts)
	local coreProcess = vim.system(vim.api.nvim_get_runtime_file("core/build/nvim-glsl-core", false), {
		stdin = true,
		stdout = function(err, data)
			if data ~= nil then
				vim.schedule(function()
					print(data)
				end)
			end
		end,
	})
	coreProcess:write("\1")
	coreProcess:write(optionsBinaryStream:length())
	coreProcess:write(optionsBinaryStream:str())

	vim.api.nvim_create_user_command("GlslLint", function()
		coreProcess:write("\2")
		local bufferBinaryStream = BinaryStream.new()
		bufferBinaryStream:append(vim.api.nvim_buf_get_name(0))
		bufferBinaryStream:append(table.concat(vim.api.nvim_buf_get_lines(0, 0, -1, false), "\n"))
		coreProcess:write(bufferBinaryStream:str())
	end, { desc = "Check the current shader with glslang now" })
end

return M

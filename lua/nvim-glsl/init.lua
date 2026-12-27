local M = {}

local BinaryStream = require("nvim-glsl.BinaryStream")
local namespace = vim.api.nvim_create_namespace("nvim-glsl")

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

local MessageType = {
	EXIT = 0,
	INVALID = 1,
	CONFIG_REQUEST = 2,
	CONFIG_SUCCESS = 3,
	CONFIG_FAILED = 4,
	LINT_REQUEST = 5,
	LINT_SUCCESS = 6,
	LINT_FAILED = 7,
}

--- @type vim.SystemObj
local coreProcess = nil

function M.stop()
	if coreProcess and not coreProcess:is_closing() then
		coreProcess:write(string.char(MessageType.EXIT))
		coreProcess:wait(1000)
		if not coreProcess:is_closing() then
			coreProcess:close()
		end
	end
end

function M.deactivate()
	M.stop()
end

local function lint(buf)
	if type(buf) ~= "number" then
		buf = vim.api.nvim_get_current_buf()
	end
	if vim.bo[buf].filetype ~= "glsl" then
		return
	end
	coreProcess:write(string.char(MessageType.LINT_REQUEST))
	local bufferBinaryStream = BinaryStream.new()
	bufferBinaryStream:append(buf)
	bufferBinaryStream:append(vim.api.nvim_buf_get_name(buf))
	bufferBinaryStream:append(table.concat(vim.api.nvim_buf_get_lines(buf, 0, -1, false), "\n"))
	coreProcess:write(bufferBinaryStream:str())
end

--- @param opts? Options See `:help nvim-glsl-config` for documentation
function M.setup(opts)
	M.stop()
	local optionsBinaryStream = getOptionsAsBinary(opts)
	coreProcess = vim.system(vim.api.nvim_get_runtime_file("core/build/nvim-glsl-core", false), {
		stdin = true,
		-- TODO: There is a very real issue here with the fact that I assume this function is called exactly once per message
		stdout = function(_, data)
			if data ~= nil then
				vim.schedule(function()
					local binaryStream = BinaryStream.new(data)
					local messageType = binaryStream:readByte()
					if messageType == MessageType.CONFIG_FAILED then
						-- TODO: How did you do this...
					elseif messageType == MessageType.CONFIG_SUCCESS then
						-- Uhhh idk I don't really need to know this I only need to know if it failed
					elseif messageType == MessageType.LINT_FAILED then
						local buf = binaryStream:readNumber()
						local diagnostics = {} --- @type vim.Diagnostic.Set[]
						for _ = binaryStream:readNumber(), 1, -1 do
							local msg = binaryStream:readString()
							local line = binaryStream:readNumber()
							local col = binaryStream:readNumber()
							local severity = binaryStream:readByte()
							diagnostics[#diagnostics + 1] = {
								col = col,
								lnum = line,
								message = msg,
								severity = severity,
								source = "glslang",
							}
						end
						vim.diagnostic.set(namespace, buf, diagnostics)
					elseif messageType == MessageType.LINT_SUCCESS then
						local buf = binaryStream:readNumber()
						print(binaryStream:readString())
						vim.diagnostic.reset(namespace, buf)
					else
						print("Unhandled message type " .. messageType)
					end
				end)
			end
		end,
	})

	coreProcess:write(string.char(MessageType.CONFIG_REQUEST))
	coreProcess:write(optionsBinaryStream:lengthStr())
	coreProcess:write(optionsBinaryStream:str())

	local group = vim.api.nvim_create_augroup("nvim-glsl", { clear = true })
	vim.api.nvim_create_autocmd(
		{ "TextChanged", "TextChangedI", "TextChangedP", "InsertLeave", "BufEnter", "BufWritePost" },
		{
			group = group,
			callback = function(event)
				if vim.bo[event.buf].filetype == "glsl" then
					lint(event.buf)
				end
			end,
		}
	)
	vim.api.nvim_create_user_command("GlslLint", function()
		lint(vim.api.nvim_get_current_buf())
	end, { desc = "Check the current shader with glslang now" })
end

return M

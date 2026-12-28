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
		vert = { "SHADER_TYPE_VERTEX" },
		tesc = { "SHADER_TYPE_TESSELLATION_CONTROL" },
		tese = { "SHADER_TYPE_TESSELLATION_EVALUATION" },
		geom = { "SHADER_TYPE_GEOMETRY" },
		frag = { "SHADER_TYPE_FRAGMENT" },
		comp = { "SHADER_TYPE_COMPUTE" },
		rgen = { "SHADER_TYPE_RAYGEN" },
		rint = { "SHADER_TYPE_INTERSECTION" },
		rahit = { "SHADER_TYPE_ANY_HIT" },
		rchit = { "SHADER_TYPE_CLOSEST_HIT" },
		rmiss = { "SHADER_TYPE_MISS" },
		rcall = { "SHADER_TYPE_CALLABLE" },
		task = { "SHADER_TYPE_TASK" },
		mesh = { "SHADER_TYPE_MESH" },
	},
}

--- @type Options?
local globalOptions = nil

--- Finds the nearest project config file to the given buffer and returns the contents
--- @param buf integer The index of the buffer to find the config for
--- @return Options
local function getProjectConfig(buf)
	local bufferPath = vim.api.nvim_buf_get_name(buf)
	if bufferPath == "" or not vim.uv.fs_stat(vim.fs.dirname(bufferPath)) then
		bufferPath = vim.fs.joinpath(vim.fn.getcwd(), bufferPath ~= "" and vim.fs.basename(bufferPath) or "unnamed")
	end
	local configPath = vim.fs.find(
		".nvim-glsl.json",
		{ upward = true, path = vim.fs.dirname(bufferPath), type = "file", stop = vim.fs.dirname(vim.fn.getcwd()) }
	)[1]
	if configPath == nil then
		return {}
	end
	local configDir = vim.fs.dirname(vim.fs.abspath(configPath)) .. "/"
	local ok, data = pcall(vim.json.decode, table.concat(vim.fn.readfile(configPath), "\n"))
	if not ok then
		-- TODO: Handle failure
		return {}
	end
	---@type Options
	local options = {
		debounce_ms = data.debounce_ms,
		target_env = data.target_env,
		relative_include_dirs = nil,
		system_include_dirs = nil,
		defines = data.defines,
		implicit_extensions = data.implicit_extensions,
		preamble = data.preamble,
		stage_defines = nil,
	}
	if data.relative_include_dirs ~= nil then
		options.relative_include_dirs = {}
		for _, dir in ipairs(data.relative_include_dirs) do
			options.relative_include_dirs[#options.relative_include_dirs + 1] = configDir .. dir
		end
	end
	if data.system_include_dirs ~= nil then
		options.system_include_dirs = {}
		for _, dir in ipairs(data.system_include_dirs) do
			options.system_include_dirs[#options.system_include_dirs + 1] = configDir .. dir
		end
	end
	if data.stage_defines ~= nil then
		local function store(field)
			if data.stage_defines[field] ~= nil then
				options.stage_defines[field] = data.stage_defines[field]
			end
		end
		options.stage_defines = {}
		store("vert")
		store("tesc")
		store("tese")
		store("geom")
		store("frag")
		store("comp")
		store("rgen")
		store("rint")
		store("rahit")
		store("rchit")
		store("rmiss")
		store("rcall")
		store("task")
		store("mesh")
	end
	return options
end

local function getOptionsAsBinary()
	local binaryStream = BinaryStream.new()

	local projectOptions = getProjectConfig(0)

	--- @return number|string|boolean|string[]
	local function default(field)
		if projectOptions ~= nil and projectOptions[field] ~= nil then
			return projectOptions[field]
		end
		if globalOptions ~= nil and globalOptions[field] ~= nil then
			return globalOptions[field]
		end
		return DEFAULT_OPTIONS[field]
	end

	binaryStream:append(default("debounce_ms"))

	-- TODO: Clean this up and validate the project options as well
	if
		globalOptions ~= nil
		and globalOptions.target_env ~= nil
		and not (
			globalOptions.target_env == "vulkan1.0"
			or globalOptions.target_env == "vulkan1.1"
			or globalOptions.target_env == "vulkan1.2"
			or globalOptions.target_env == "vulkan1.3"
			or globalOptions.target_env == "vulkan1.4"
		)
	then
		-- TODO: Log warning
		binaryStream:append(DEFAULT_OPTIONS.target_env)
	else
		binaryStream:append(default("target_env"))
	end

	binaryStream:append(default("relative_include_dirs"))
	binaryStream:append(default("system_include_dirs"))
	local defines = default("defines")
	defines[#defines + 1] = "__NVIM__"
	binaryStream:append(defines)
	binaryStream:append(default("implicit_extensions"))
	binaryStream:append(default("preamble"))

	--- @return string[]
	local function defaultStageDefine(field)
		if
			projectOptions ~= nil
			and projectOptions.stage_defines ~= nil
			and projectOptions.stage_defines[field] ~= nil
		then
			return projectOptions.stage_defines[field]
		end
		if
			globalOptions ~= nil
			and globalOptions.stage_defines ~= nil
			and globalOptions.stage_defines[field] ~= nil
		then
			return globalOptions.stage_defines[field]
		end
		return DEFAULT_OPTIONS.stage_defines[field]
	end
	binaryStream:append(defaultStageDefine("vert"))
	binaryStream:append(defaultStageDefine("tesc"))
	binaryStream:append(defaultStageDefine("tese"))
	binaryStream:append(defaultStageDefine("geom"))
	binaryStream:append(defaultStageDefine("frag"))
	binaryStream:append(defaultStageDefine("comp"))
	binaryStream:append(defaultStageDefine("rgen"))
	binaryStream:append(defaultStageDefine("rint"))
	binaryStream:append(defaultStageDefine("rahit"))
	binaryStream:append(defaultStageDefine("rchit"))
	binaryStream:append(defaultStageDefine("rmiss"))
	binaryStream:append(defaultStageDefine("rcall"))
	binaryStream:append(defaultStageDefine("task"))
	binaryStream:append(defaultStageDefine("mesh"))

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
		local binaryStream = BinaryStream.new()
		binaryStream:appendByte(MessageType.EXIT)
		binaryStream:write(coreProcess)
		coreProcess:wait(1000)
		if not coreProcess:is_closing() then
			coreProcess:close()
		end
	end
end

function M.deactivate()
	M.stop()
end

local function initConfig(buf)
	if type(buf) ~= "number" then
		buf = vim.api.nvim_get_current_buf()
	end
	if vim.bo[buf].filetype ~= "glsl" then
		return
	end
	local messageBinaryStream = BinaryStream.new()
	messageBinaryStream:appendByte(MessageType.CONFIG_REQUEST)
	messageBinaryStream:append(buf)
	messageBinaryStream:append(vim.api.nvim_buf_get_name(buf))
	messageBinaryStream:append(getOptionsAsBinary():str())
	messageBinaryStream:write(coreProcess)
end

local function lint(buf)
	if type(buf) ~= "number" then
		buf = vim.api.nvim_get_current_buf()
	end
	if vim.bo[buf].filetype ~= "glsl" then
		return
	end
	local binaryStream = BinaryStream.new()
	binaryStream:appendByte(MessageType.LINT_REQUEST)
	binaryStream:append(buf)
	binaryStream:append(vim.api.nvim_buf_get_name(buf))
	binaryStream:append(table.concat(vim.api.nvim_buf_get_lines(buf, 0, -1, false), "\n"))
	binaryStream:write(coreProcess)
end

local binaryStreams = {} ---@type BinaryStream[]
local incompleteSize = "" ---@type string

---@param data string
local function readData(data)
	data = incompleteSize .. data
	if #binaryStreams > 0 and not binaryStreams[#binaryStreams]:filled() then
		local bytesWritten = binaryStreams[#binaryStreams]:fill(data)
		if bytesWritten < #data then
			data = data:sub(bytesWritten + 1)
		else
			data = ""
		end
	end
	while #data > 0 and (#binaryStreams == 0 or binaryStreams[#binaryStreams]:filled()) do
		if #binaryStreams > 16 then
			assert(false)
		end
		if #data < 8 then
			incompleteSize = data
			break
		else
			incompleteSize = ""
			local lengthStream = BinaryStream.new(data, 8)
			assert(lengthStream:filled())
			data = data:sub(9)
			binaryStreams[#binaryStreams + 1] = BinaryStream.new(data, lengthStream:readNumber())
			if binaryStreams[#binaryStreams]:filled() then
				assert(
					#data >= binaryStreams[#binaryStreams]:length(),
					#data .. "<" .. binaryStreams[#binaryStreams]:length()
				)
				data = data:sub(binaryStreams[#binaryStreams]:length() + 1)
			end
		end
	end
end

--- @param opts? Options See `:help nvim-glsl-config` for documentation
function M.setup(opts)
	M.stop()
	globalOptions = opts
	coreProcess = vim.system(vim.api.nvim_get_runtime_file("core/build/nvim-glsl-core", false), {
		stdin = true,
		stderr = function(_, data)
			vim.schedule(function()
				if data ~= nil then
					-- print(data)
				end
			end)
		end,
		stdout = function(_, data)
			if data ~= nil then
				readData(data)
				vim.schedule(function()
					if binaryStreams[1] == nil or not binaryStreams[1]:filled() then
						print("No binary stream available")
						return
					end
					if binaryStreams[1]:length() == 0 then
						print("removing empty stream")
						table.remove(binaryStreams, 1)
						return
					end
					local binaryStream = binaryStreams[1]
					local messageType = binaryStream:readByte()
					if messageType == MessageType.CONFIG_FAILED then
						-- TODO: How did you do this...
					elseif messageType == MessageType.CONFIG_SUCCESS then
						lint(binaryStream:readNumber())
					elseif messageType == MessageType.LINT_FAILED then
						local buf = binaryStream:readNumber()
						initConfig(buf)
					elseif messageType == MessageType.LINT_SUCCESS then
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
					else
						print("Unhandled message type " .. (messageType or "nil"))
					end
					table.remove(binaryStreams, 1)
				end)
			end
		end,
	})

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

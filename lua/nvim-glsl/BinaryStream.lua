---@class BinaryStream
---@field private data string The internal data
---@field private len integer The length of the data. Might be longer than #self.data
---@field private pos integer The position to read from
local BinaryStream = {}
BinaryStream.__index = BinaryStream

local ffi = require("ffi")

--- Create a new BinaryStream
--- @param stream? string The starting binary stream, used for a string intended to be read from
--- @param length? integer The length of the starting binary stream
--- @return BinaryStream
function BinaryStream.new(stream, length)
	if stream == nil then
		stream = ""
	end
	local self = setmetatable({}, BinaryStream)
	if length ~= nil and length <= #stream then
		self.data = stream:sub(1, length)
	else
		self.data = stream
	end
	self.len = length or #self.data
	self.pos = 1
	return self
end

--- Fills the binary stream with the given data until the stream is full or the data runs out
--- @param data string The data to fill the stream with
--- @return integer count The number of bytes written
function BinaryStream:fill(data)
	if self:filled() then
		return 0
	end
	local count = self.len - #self.data ---@type integer
	if count <= #data then
		self.data = self.data .. data:sub(1, count)
		return count
	else
		self.data = self.data .. data
		return #data
	end
end

--- Checks if the stream has been filled with its starting data or not
--- @return boolean
function BinaryStream:filled()
	return self.len <= #self.data
end

--- Get the string representation of the stream
--- @return string
function BinaryStream:str()
	return self.data
end

--- Get the length of the stream
--- @return integer
function BinaryStream:length()
	return #self.data
end

--- Get the length as a litte-endian uint64_t byte string
--- @return string
function BinaryStream:lengthStr()
	return ffi.string(ffi.new("uint64_t[1]", #self.data), 8)
end

--- @private
--- @param num integer The number of bytes to read
--- @return string
function BinaryStream:readRaw(num)
	local data = self.data:sub(self.pos, self.pos + num - 1)
	assert(
		self.pos + num <= #self.data + 1,
		"{pos: " .. self.pos .. ", num: " .. num .. ", #data: " .. #self.data .. "}"
	)
	self.pos = self.pos + num
	return data
end

--- Reads a single byte from the stream
--- @return integer
function BinaryStream:readByte()
	local val = string.byte(self:readRaw(1))
	assert(val ~= nil, "{#data: " .. #self.data .. ", pos: " .. self.pos .. "}")
	return val
end

--- Reads an unsigned 64 bit integer from its little-endian representation in the stream
--- @return integer
function BinaryStream:readNumber()
	return tonumber(ffi.cast("const uint64_t*", self:readRaw(8))[0]) or 0
end

--- Reads a string from the stream
--- @return string
function BinaryStream:readString()
	return self:readRaw(self:readNumber())
end

--- @private
--- @param data string The data to append to the stream
function BinaryStream:appendRaw(data)
	self.data = self.data .. data
	self.pos = self.pos + #data
end

--- Writes a byte to the end of the stream
--- @param byte integer
function BinaryStream:appendByte(byte)
	self:appendRaw(string.char(byte))
end

--- Appends some data to the end of a stream
--- @generic T: number|string|boolean|BinaryStream
--- @param data T|T[] The data to write to the stream
function BinaryStream:append(data)
	if type(data) == "number" then
		self:appendRaw(ffi.string(ffi.new("uint64_t[1]", data), 8))
	elseif type(data) == "string" then
		self:append(#data)
		self:appendRaw(data)
	elseif type(data) == "boolean" then
		if data then
			self:appendRaw("\1")
		else
			self:appendRaw("\0")
		end
	elseif type(data) == "table" then
		if getmetatable(data) == BinaryStream then
			---@cast data BinaryStream
			self:append(#data.data)
			self:appendRaw(data.data)
		else
			-- TODO: This technically accepts any table but I only want to to be arrays
			self:append(#data)
			for i = 1, #data do
				self:append(data[i])
			end
		end
	else
		assert(false, 'Invalid type "' .. type(data) .. '" passed to BinaryStream:append!')
	end
end

--- Writes the binary stream to the given SystemObj
--- @param systemObj vim.SystemObj The SystemObj to write the stream to
function BinaryStream:write(systemObj)
	systemObj:write(self:lengthStr())
	systemObj:write(self:str())
end

return BinaryStream

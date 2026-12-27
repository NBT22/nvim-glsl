---@class BinaryStream
---@field private data string The internal data
local BinaryStream = {}
BinaryStream.__index = BinaryStream

local ffi = require("ffi")

--- Create a new BinaryStream
--- @param stream? string The starting binary stream, used for a string intended to be read from
--- @return BinaryStream
function BinaryStream.new(stream)
	if stream == nil then
		stream = ""
	end
	local self = setmetatable({}, BinaryStream)
	self.data = stream
	self.pos = 1
	return self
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
	return ffi.string(ffi.new("uint64_t[1]", self:length()), 8)
end

--- @private
--- @param num integer The number of bytes to read
--- @return string
function BinaryStream:readRaw(num)
	local data = self.data:sub(self.pos, self.pos + num - 1)
	self.pos = self.pos + num
	return data
end

--- Reads a single byte from the stream
--- @return integer
function BinaryStream:readByte()
	return string.byte(self:readRaw(1))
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

--- Appends some data to the end of a stream
--- @generic T: number|string|boolean
--- @param data T The data to write to the stream
--- @param default? T The default data to write, if the `data` param is nil
function BinaryStream:append(data, default)
	if data == nil and default ~= nil then
		self:append(default)
	elseif type(data) == "number" then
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
	else
		-- TODO: Error
	end
end

--- Appends an array of data to the stream
--- @generic T: number|string|boolean
--- @param array T[] The data to write to the stream
--- @param default? T[] The default data to write, if the `array` param is nil
function BinaryStream:appendArray(array, default)
	if array == nil then
		if default ~= nil then
			self:appendArray(default)
		else
			self:append(0)
		end
	else
		self:append(#array)
		for i = 1, #array do
			self:append(array[i])
		end
	end
end

return BinaryStream

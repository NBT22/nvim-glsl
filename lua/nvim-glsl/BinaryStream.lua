local BinaryStream = {}
BinaryStream.__index = BinaryStream

local ffi = require("ffi")

function BinaryStream.new(stream)
	if stream == nil then
		stream = ""
	end
	local self = setmetatable({}, BinaryStream)
	self.data = stream
	self.pos = 1
	return self
end

function BinaryStream:str()
	return self.data
end

function BinaryStream:length()
	return #self.data
end

function BinaryStream:lengthStr()
	return ffi.string(ffi.new("uint64_t[1]", self:length()), 8)
end

function BinaryStream:readRaw(num)
	local data = self.data:sub(self.pos, self.pos + num)
	self.pos = self.pos + num
	return data
end

function BinaryStream:readByte()
	return string.byte(self:readRaw(1))
end

function BinaryStream:readNumber()
	return tonumber(ffi.cast("const uint64_t*", self:readRaw(8))[0])
end

function BinaryStream:readString()
	return self:readRaw(self:readNumber())
end

function BinaryStream:appendRaw(data)
	self.data = self.data .. data
	self.pos = self.pos + #data
end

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

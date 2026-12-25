local BinaryStream = {}
BinaryStream.__index = BinaryStream

--- A slightly evil but 100% functional way to convert a number to a string representing a uint64_t
--- @param val number The number to convert to a byte string
--- @return string str The number as a little-endian byte string
local function numberToString(val)
	local str = ""
	for _ = 1, 8 do
		str = str .. string.char(val % 256)
		val = val / 256
	end
	return str
end

function BinaryStream.new()
	local self = setmetatable({}, BinaryStream)
	self.data = ""
	return self
end

function BinaryStream:str()
	return self.data
end

function BinaryStream:length()
	return numberToString(#self.data)
end

function BinaryStream:appendRaw(data)
	self.data = self.data .. data
end

function BinaryStream:append(data, default)
	if data == nil and default ~= nil then
		self:append(default)
	elseif type(data) == "number" then
		self:appendRaw(numberToString(data))
	elseif type(data) == "string" then
		self:appendRaw(numberToString(#data))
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

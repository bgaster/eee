eee_version="v1.0.0"

function tick()
  -- blink_led()
end

-- MIDI
midi_out = function(msg)
  if msg and msg.type then
    msg_to_midi_tx[msg.type](msg)
  else
    midi_tx_many(msg)
  end
end

midi_tx_many = function(d)
  if #d > 0 then
    for i=0, ((#d - 1)// 3) do
      midi_tx(d[3 * i + 1], d[3 * i + 2], d[3 * i + 3])
    end
  end
end

msg_to_midi_tx = {
  note_on = function(msg) midi_tx(0x90 + (msg.ch or 1)-1, msg.note, msg.vel or 100) end,
  note_off = function(msg) midi_tx(0x80 + (msg.ch or 1)-1, msg.note, msg.vel or 100) end,
  cc = function(msg) midi_tx(0xb0 + (msg.ch or 1) - 1, msg.cc, msg.val) end,
  pitchbend = function(msg) midi_tx(0xe0 + (msg.ch or 1) - 1, msg.val & 0x7f, (msg.val >> 7) & 0x7f) end,
  key_pressure = function(msg) midi_tx(0xa0 + (msg.ch or 1) - 1, msg.note, msg.val) end,
  channel_pressure = function(msg) midi_tx(0xd0 + (msg.ch or 1) - 1, msg.val) end,
  program_change = function(msg) midi_tx(0xc0 + (msg.ch or 1) - 1, msg.val) end,
  start = function(msg) midi_tx(0xfa) end,
  stop = function(msg) midi_tx(0xfc) end,
  continue = function(msg) midi_tx(0xfb) end,
  clock = function(msg) midi_tx(0xf8) end,
  song_position = function(msg) midi_tx(0xf2, msg.lsb, msg.msb) end,
  song_select = function(msg) midi_tx(0xf3, msg.val) end,
  sysex = function(msg) midi_tx_many(msg.raw) end,
  other = function(msg) midi_tx_many(msg.raw) end
}

function midi_to_msg(data)
  local msg = {}
  -- note on
  if data[1] & 0xf0 == 0x90 then
    msg = { note = data[2], vel = data[3], ch = data[1] - 0x90 + 1 }
    if data[3] > 0 then msg.type = "note_on"
    elseif data[3] == 0 then -- if velocity is zero then send note off
      msg.type = "note_off"
    end
    -- note off
  elseif data[1] & 0xf0 == 0x80 then
    msg = { type = "note_off", note = data[2], vel = data[3], ch = data[1] - 0x80 + 1 }
    -- cc
  elseif data[1] & 0xf0 == 0xb0 then
    msg = { type = "cc", cc = data[2], val = data[3], ch = data[1] - 0xb0 + 1 }
    -- pitchbend
  elseif data[1] & 0xf0 == 0xe0 then
    msg = { type = "pitchbend", val = data[2] + (data[3] << 7), ch = data[1] - 0xe0 + 1 }
    -- key pressure
  elseif data[1] & 0xf0 == 0xa0 then
    msg = { type = "key_pressure", note = data[2], val = data[3], ch = data[1] - 0xa0 + 1 }
    -- channel pressure
  elseif data[1] & 0xf0 == 0xd0 then
    msg = { type = "channel_pressure", val = data[2], ch = data[1] - 0xd0 + 1 }
    -- program change
  elseif data[1] & 0xf0 == 0xc0 then
    msg = { type = "program_change", val = data[2], ch = data[1] - 0xc0 + 1 }
    -- start
  elseif data[1] == 0xfa then
    msg.type = "start"
    -- stop
  elseif data[1] == 0xfc then
    msg.type = "stop"
    -- continue
  elseif data[1] == 0xfb then
    msg.type = "continue"
    -- clock
  elseif data[1] == 0xf8 then
    msg.type = "clock"
    -- song position pointer
  elseif data[1] == 0xf2 then
    msg = { type = "song_position", lsb = data[2], msb = data[3] }
    -- song select
  elseif data[1] == 0xf3 then
    msg = { type = "song_select", val = data[2] }
    -- active sensing (should probably ignore)
  elseif data[1] == 0xfe then
    -- do nothing
    -- system exclusive
  elseif data[1] == 0xf0 then
    msg = { type = "sysex", raw = data, }
    -- everything else
  else
    msg = { type = "other", raw = data, }
  end
  return msg
end

-- midi helper shortcuts
midi_note_on = function(note, vel, ch)
  midi_tx((ch or 1)-1 + 0x90, note or 66, vel or 100)
end
midi_note_off = function(note, vel, ch)
  midi_tx((ch or 1)-1 + 0x80, note or 66, vel or 100)
end
midi_cc = function(cc, val, ch)
  midi_tx((ch or 1)-1 + 0xb0, cc or 1, val or 100)
end


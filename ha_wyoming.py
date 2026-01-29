import asyncio
import aiofiles
import binascii
from wyoming.asr import Transcribe, Transcript
from wyoming.audio import AudioChunk, AudioStart, AudioStop
from wyoming.client import AsyncTcpClient
from wyoming.event import async_read_event, write_event
import io

# Patch AsyncTcpClient to add write_event_and_log

async def write_event_and_log(self, event):
    # Serialize to bytes using write_event
    buffer = io.BytesIO()
    write_event(event, buffer)
    data = buffer.getvalue()
    
    print("\n--- Python TX raw bytes ---")
    print(f"Length: {len(data)} bytes")
    print("Hex:", binascii.hexlify(data).decode())
    print("Event type:", event.type)
    print("JSON:", event.to_dict())
    self._writer.write(data)  # write() is NOT async
    await self._writer.drain()  # drain() IS async

AsyncTcpClient.write_event_and_log = write_event_and_log


async def send_transcription_request(audio_path, host="192.168.0.108", port=3003):
    client = AsyncTcpClient(host, port)

    async with client:
        # These are internal attributes, but required for async_read_event
        reader = client._reader

        # 1. Start session
        await client.write_event_and_log(Transcribe().event())

        # 2. Send header (16kHz, 16-bit, Mono PCM)
        await client.write_event_and_log(AudioStart(rate=16000, width=2, channels=1).event())

        # 3. Stream audio
        async with aiofiles.open(audio_path, mode="rb") as f:
            while chunk := await f.read(4096):
                await client.write_event_and_log(
                    AudioChunk(audio=chunk, rate=16000, width=2, channels=1).event()
                )

        # 4. Stop audio
        await client.write_event_and_log(AudioStop().event())

        # 5. Read response
        while True:
            event = await async_read_event(reader)
            if event is None:
                break

            if Transcript.is_type(event.type):
                transcript = Transcript.from_event(event)
                print(f"Transcription: {transcript.text}")
                break

if __name__ == "__main__":
    asyncio.run(send_transcription_request("samples_jfk.wav"))
import asyncio
import aiofiles
from wyoming.asr import Transcribe, Transcript
from wyoming.audio import AudioChunk, AudioStart, AudioStop
from wyoming.client import AsyncTcpClient
from wyoming.event import async_read_event

async def send_transcription_request(audio_path, host="192.168.0.13", port=10300):
    client = AsyncTcpClient(host, port)
    
    async with client:
        # These are internal attributes, but required for async_read_event
        reader = client._reader 

        # 1. Start session
        await client.write_event(Transcribe().event())
        
        # 2. Send header (16kHz, 16-bit, Mono PCM)
        await client.write_event(AudioStart(rate=16000, width=2, channels=1).event())

        # 3. Stream audio
        async with aiofiles.open(audio_path, mode="rb") as f:
            while chunk := await f.read(4096):
                await client.write_event(
                    AudioChunk(audio=chunk, rate=16000, width=2, channels=1).event()
                )

        # 4. Stop audio
        await client.write_event(AudioStop().event())

        # 5. Read response
        while True:
            event = await async_read_event(reader)
            if event is None:
                break
                
            # FIXED: Use is_type instead of is_event
            if Transcript.is_type(event.type):
                transcript = Transcript.from_event(event)
                print(f"Transcription: {transcript.text}")
                break

if __name__ == "__main__":
    asyncio.run(send_transcription_request("samples_jfk.wav"))

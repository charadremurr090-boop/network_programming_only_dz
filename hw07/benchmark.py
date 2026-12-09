import asyncio
import time
import grpc
import greet_pb2
import greet_pb2_grpc

async def make_request(stub):
    return await stub.SayHello(greet_pb2.HelloRequest(name="Test"))

async def run_benchmark():
    async with grpc.aio.insecure_channel('localhost:50051') as channel:
        stub = greet_pb2_grpc.GreeterStub(channel)
        N = 100
        req = greet_pb2.HelloRequest(name="PerfTest")

        # Последовательно
        start = time.perf_counter()
        for _ in range(N):
            await stub.SayHello(req)
        seq_time = time.perf_counter() - start
        print(f"Последовательно ({N} запросов): {seq_time:.4f} сек")

        # Параллельно
        start = time.perf_counter()
        tasks = [make_request(stub) for _ in range(N)]
        await asyncio.gather(*tasks) # Запускаем все задачи одновременно
        par_time = time.perf_counter() - start
        print(f"Параллельно ({N} запросов):    {par_time:.4f} сек")

        print(f"Ускорение: {seq_time / par_time:.2f}x")

if __name__ == '__main__':
    asyncio.run(run_benchmark())
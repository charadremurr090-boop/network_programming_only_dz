import asyncio
import grpc
import greet_pb2
import greet_pb2_grpc

async def run():
    async with grpc.aio.insecure_channel('localhost:50051') as channel:
        stub = greet_pb2_grpc.GreeterStub(channel)
        
        try:
            #  1. Unary Async
            print("Unary Call")
            response = await stub.SayHello(greet_pb2.HelloRequest(name="User"))
            print(response.message)

            #  2. Server Streaming Async
            print("\n Server Streaming Call")
            request = greet_pb2.HelloRequest(name="User", count=3)
            async for response in stub.SayHellos(request):
                print(response.message)
                
        except grpc.aio.AioRpcError as e:
            # Обработка ошибок
            print(f"gRPC Error! Code: {e.code()}, Details: {e.details()}")

if __name__ == '__main__':
    asyncio.run(run())
import asyncio
import grpc
from concurrent import futures
import greet_pb2
import greet_pb2_grpc

class GreeterServicer(greet_pb2_grpc.GreeterServicer):
    # 1. Unary вызов
    async def SayHello(self, request, context):
        return greet_pb2.HelloReply(message=f"Hello, {request.name}!")

    # 2. Server Streaming вызов
    async def SayHellos(self, request, context):
        for i in range(request.count):
            if context.cancelled():
                return
            yield greet_pb2.HelloReply(message=f"Hello {request.name} ({i+1})")
            await asyncio.sleep(0.1) # Имитация задержки

async def serve():
    server = grpc.aio.server()
    greet_pb2_grpc.add_GreeterServicer_to_server(GreeterServicer(), server)
    server.add_insecure_port('[::]:50051')
    print("Server started on port 50051")
    await server.start()
    await server.wait_for_termination()

if __name__ == '__main__':
    asyncio.run(serve())
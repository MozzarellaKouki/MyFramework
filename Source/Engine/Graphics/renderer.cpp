
#include "Engine/Core/main.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Graphics/renderTexture.h"
#include <io.h>

#include "Engine/Core/debugUtils.h"


D3D_FEATURE_LEVEL       Renderer::m_FeatureLevel = D3D_FEATURE_LEVEL_11_0;

ID3D11Device*           Renderer::m_Device{};
ID3D11DeviceContext*    Renderer::m_DeviceContext{};
IDXGISwapChain*         Renderer::m_SwapChain{};
ID3D11RenderTargetView* Renderer::m_RenderTargetView{};
ID3D11DepthStencilView* Renderer::m_DepthStencilView{};


ID3D11Buffer*			Renderer::m_WorldBuffer{};
ID3D11Buffer*			Renderer::m_ViewBuffer{};
ID3D11Buffer*			Renderer::m_ProjectionBuffer{};
ID3D11Buffer*			Renderer::m_MaterialBuffer{};
ID3D11Buffer*			Renderer::m_LightBuffer{};
ID3D11Buffer*           Renderer::m_SpriteAnimationBuffer{};
ID3D11Buffer*           Renderer::m_PosterizeBuffer{};
ID3D11Buffer*           Renderer::m_GrayscaleBuffer{};
ID3D11Buffer*           Renderer::m_RadialBlurBuffer{};


ID3D11DepthStencilState* Renderer::m_DepthStateEnable{};
ID3D11DepthStencilState* Renderer::m_DepthStateDisable{};


ID3D11BlendState*		Renderer::m_BlendState{};
ID3D11BlendState*		Renderer::m_BlendStateATC{};
ID3D11BlendState* Renderer::m_BlendStateAdditive{};





void Renderer::Init()
{
	HRESULT hr = S_OK;




	// デバイス、スワップチェーン作成
	DXGI_SWAP_CHAIN_DESC swapChainDesc{};
	swapChainDesc.BufferCount = 1;
	swapChainDesc.BufferDesc.Width = Engine::GetScreenWidth();
	swapChainDesc.BufferDesc.Height = Engine::GetScreenHeight();
	swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.BufferDesc.RefreshRate.Numerator = 60;
	swapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.OutputWindow = GetWindow();
	swapChainDesc.SampleDesc.Count = 1;
	swapChainDesc.SampleDesc.Quality = 0;
	swapChainDesc.Windowed = Engine::IsFullscreen() ? FALSE : TRUE;

	hr = D3D11CreateDeviceAndSwapChain( NULL,
										D3D_DRIVER_TYPE_HARDWARE,
										NULL,
										0,
										NULL,
										0,
										D3D11_SDK_VERSION,
										&swapChainDesc,
										&m_SwapChain,
										&m_Device,
										&m_FeatureLevel,
										&m_DeviceContext );






	// レンダーターゲットビュー作成
	ID3D11Texture2D* renderTarget{};
	m_SwapChain->GetBuffer( 0, __uuidof( ID3D11Texture2D ), ( LPVOID* )&renderTarget );
	m_Device->CreateRenderTargetView( renderTarget, NULL, &m_RenderTargetView );
	renderTarget->Release();


	// デプスステンシルバッファ作成
	ID3D11Texture2D* depthStencile{};
	D3D11_TEXTURE2D_DESC textureDesc{};
	textureDesc.Width = swapChainDesc.BufferDesc.Width;
	textureDesc.Height = swapChainDesc.BufferDesc.Height;
	textureDesc.MipLevels = 1;
	textureDesc.ArraySize = 1;
	textureDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;   //24bit 深度（16bit だと遠くで水面と地面がちらつく）+ 8bit ステンシル
	textureDesc.SampleDesc = swapChainDesc.SampleDesc;
	textureDesc.Usage = D3D11_USAGE_DEFAULT;
	textureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	textureDesc.CPUAccessFlags = 0;
	textureDesc.MiscFlags = 0;
	m_Device->CreateTexture2D(&textureDesc, NULL, &depthStencile);

	// デプスステンシルビュー作成
	D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc{};
	depthStencilViewDesc.Format = textureDesc.Format;
	depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	depthStencilViewDesc.Flags = 0;
	m_Device->CreateDepthStencilView(depthStencile, &depthStencilViewDesc, &m_DepthStencilView);
	depthStencile->Release();


	m_DeviceContext->OMSetRenderTargets(1, &m_RenderTargetView, m_DepthStencilView);





	// ビューポート設定
	D3D11_VIEWPORT viewport;
	viewport.Width = (FLOAT)Engine::GetScreenWidth();
	viewport.Height = (FLOAT)Engine::GetScreenHeight();
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0;
	viewport.TopLeftY = 0;
	m_DeviceContext->RSSetViewports( 1, &viewport );



	// ラスタライザステート設定
	D3D11_RASTERIZER_DESC rasterizerDesc{};
	rasterizerDesc.FillMode = D3D11_FILL_SOLID; 
	rasterizerDesc.CullMode = D3D11_CULL_BACK; 
	rasterizerDesc.DepthClipEnable = TRUE; 
	rasterizerDesc.MultisampleEnable = FALSE; 

	ID3D11RasterizerState *rs;
	m_Device->CreateRasterizerState( &rasterizerDesc, &rs );

	m_DeviceContext->RSSetState( rs );




	// ブレンドステート設定
	D3D11_BLEND_DESC blendDesc{};
	blendDesc.AlphaToCoverageEnable = FALSE;
	blendDesc.IndependentBlendEnable = FALSE;
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

	m_Device->CreateBlendState( &blendDesc, &m_BlendState );

	blendDesc.AlphaToCoverageEnable = TRUE;
	m_Device->CreateBlendState( &blendDesc, &m_BlendStateATC );

	// 加算ブレンドステート作成
	blendDesc.AlphaToCoverageEnable = FALSE;

	// RGBを「元の色 + 重ねる色」にする
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;

	// アルファ値の設定
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;

	blendDesc.RenderTarget[0].RenderTargetWriteMask =
		D3D11_COLOR_WRITE_ENABLE_ALL;

	m_Device->CreateBlendState(
		&blendDesc,
		&m_BlendStateAdditive
	);

	float blendFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	m_DeviceContext->OMSetBlendState(m_BlendState, blendFactor, 0xffffffff );





	// デプスステンシルステート設定
	D3D11_DEPTH_STENCIL_DESC depthStencilDesc{};
	depthStencilDesc.DepthEnable = TRUE;
	depthStencilDesc.DepthWriteMask	= D3D11_DEPTH_WRITE_MASK_ALL;
	depthStencilDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
	depthStencilDesc.StencilEnable = FALSE;

	m_Device->CreateDepthStencilState( &depthStencilDesc, &m_DepthStateEnable );//深度有効ステート

	//depthStencilDesc.DepthEnable = FALSE;
	depthStencilDesc.DepthWriteMask	= D3D11_DEPTH_WRITE_MASK_ZERO;
	m_Device->CreateDepthStencilState( &depthStencilDesc, &m_DepthStateDisable );//深度無効ステート

	m_DeviceContext->OMSetDepthStencilState( m_DepthStateEnable, NULL );




	// サンプラーステート設定
	D3D11_SAMPLER_DESC samplerDesc{};
	samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.MaxAnisotropy = 4;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	ID3D11SamplerState* samplerState{};
	m_Device->CreateSamplerState( &samplerDesc, &samplerState );

	m_DeviceContext->PSSetSamplers( 0, 1, &samplerState );



	// 定数バッファ生成
	D3D11_BUFFER_DESC bufferDesc{};
	bufferDesc.ByteWidth = sizeof(DirectX::XMFLOAT4X4);
	bufferDesc.Usage = D3D11_USAGE_DEFAULT;
	bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bufferDesc.CPUAccessFlags = 0;
	bufferDesc.MiscFlags = 0;
	bufferDesc.StructureByteStride = sizeof(float);

	m_Device->CreateBuffer(&bufferDesc, NULL, &m_WorldBuffer);
	m_DeviceContext->VSSetConstantBuffers(0, 1, &m_WorldBuffer);

	m_Device->CreateBuffer(&bufferDesc, NULL, &m_ViewBuffer);
	m_DeviceContext->VSSetConstantBuffers(1, 1, &m_ViewBuffer);

	m_Device->CreateBuffer(&bufferDesc, NULL, &m_ProjectionBuffer);
	m_DeviceContext->VSSetConstantBuffers(2, 1, &m_ProjectionBuffer);
	m_DeviceContext->PSSetConstantBuffers(2, 1, &m_ProjectionBuffer);   //ピクセルシェーダーでも、深度を距離に戻すのに使う（水の境目）


	bufferDesc.ByteWidth = sizeof(MATERIAL);
	m_Device->CreateBuffer(&bufferDesc, NULL, &m_MaterialBuffer);
	m_DeviceContext->VSSetConstantBuffers(3, 1, &m_MaterialBuffer);
	m_DeviceContext->PSSetConstantBuffers(3, 1, &m_MaterialBuffer);


	bufferDesc.ByteWidth = sizeof(LIGHT);
	m_Device->CreateBuffer(&bufferDesc, NULL, &m_LightBuffer);
	m_DeviceContext->VSSetConstantBuffers(4, 1, &m_LightBuffer);
	m_DeviceContext->PSSetConstantBuffers(4, 1, &m_LightBuffer);


	bufferDesc.ByteWidth = sizeof(SPRITE_ANIMATION);
	m_Device->CreateBuffer(&bufferDesc, NULL, &m_SpriteAnimationBuffer);
	m_DeviceContext->VSSetConstantBuffers(6, 1, &m_SpriteAnimationBuffer);


	bufferDesc.ByteWidth = sizeof(POSTERIZE);
	m_Device->CreateBuffer(&bufferDesc, NULL, &m_PosterizeBuffer);
	m_DeviceContext->PSSetConstantBuffers(7, 1, &m_PosterizeBuffer);

	bufferDesc.ByteWidth = sizeof(GRAYSCALE);
	m_Device->CreateBuffer(&bufferDesc, nullptr, &m_GrayscaleBuffer);
	m_DeviceContext->PSSetConstantBuffers(8, 1, &m_GrayscaleBuffer);

	bufferDesc.ByteWidth = sizeof(RADIAL_BLUR);
	m_Device->CreateBuffer(&bufferDesc, nullptr, &m_RadialBlurBuffer);
	m_DeviceContext->PSSetConstantBuffers(9, 1, &m_RadialBlurBuffer);





	// ライト初期化
	LIGHT light{};
	light.Enable = true;
	light.Direction = DirectX::XMFLOAT4(0.0f, -1.0f, 0.0f, 0.0f);
	light.Ambient = DirectX::XMFLOAT4(0.1f, 0.1f, 0.1f, 1.0f);
	light.Diffuse = DirectX::XMFLOAT4(1.5f, 1.5f, 1.5f, 1.0f);
	SetLight(light);



	// マテリアル初期化
	MATERIAL material{};
	material.Diffuse = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	material.Ambient = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
	SetMaterial(material);





}



void Renderer::Uninit()
{
	// GPUの描画状態を解除
	if (m_DeviceContext)
	{
		m_DeviceContext->ClearState();
	}

	// 定数バッファを解放
	if (m_WorldBuffer)          m_WorldBuffer->Release();
	if (m_ViewBuffer)           m_ViewBuffer->Release();
	if (m_ProjectionBuffer)     m_ProjectionBuffer->Release();
	if (m_MaterialBuffer)       m_MaterialBuffer->Release();
	if (m_LightBuffer)          m_LightBuffer->Release();
	if (m_SpriteAnimationBuffer) m_SpriteAnimationBuffer->Release();
	if (m_PosterizeBuffer)      m_PosterizeBuffer->Release();
	if (m_GrayscaleBuffer)      m_GrayscaleBuffer->Release();
	if (m_RadialBlurBuffer)     m_RadialBlurBuffer->Release();

	// ブレンドステートを解放
	if (m_BlendState)          m_BlendState->Release();
	if (m_BlendStateATC)       m_BlendStateATC->Release();
	if (m_BlendStateAdditive)  m_BlendStateAdditive->Release();

	// 深度ステンシルステートを解放
	if (m_DepthStateEnable)  m_DepthStateEnable->Release();
	if (m_DepthStateDisable) m_DepthStateDisable->Release();

	// 描画先関連を解放
	if (m_DepthStencilView) m_DepthStencilView->Release();
	if (m_RenderTargetView) m_RenderTargetView->Release();
	if (m_SwapChain)        m_SwapChain->SetFullscreenState(FALSE, nullptr); //フルスクリーンのまま解放してはいけない
	if (m_SwapChain)        m_SwapChain->Release();

	// 最後にContextとDeviceを解放
	if (m_DeviceContext) m_DeviceContext->Release();
	if (m_Device)        m_Device->Release();
}




void Renderer::Begin()
{
	float clearColor[4] = { 0.2196f, 0.9137f, 0.5216f, 1.0f };
	m_DeviceContext->ClearRenderTargetView( m_RenderTargetView, clearColor );
	m_DeviceContext->ClearDepthStencilView( m_DepthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0);
}



void Renderer::End()
{
	m_SwapChain->Present( 1, 0 );
}




void Renderer::SetDepthWriteEnable( bool Enable )
{
	if( Enable )
		m_DeviceContext->OMSetDepthStencilState( m_DepthStateEnable, NULL );
	else
		m_DeviceContext->OMSetDepthStencilState( m_DepthStateDisable, NULL );

}



void Renderer::SetATCEnable( bool Enable )
{
	float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };

	if (Enable)
		m_DeviceContext->OMSetBlendState(m_BlendStateATC, blendFactor, 0xffffffff);
	else
		m_DeviceContext->OMSetBlendState(m_BlendState, blendFactor, 0xffffffff);

}


void Renderer::SetBlendMode(BlendMode mode)
{
	float factor[4] = { 0,0,0,0 };

	switch (mode)
	{
	case BlendMode::Opaque:
		m_DeviceContext->OMSetBlendState(
			nullptr,
			factor,
			0xffffffff);
		//DebugLog("Opaque");
		break;

	case BlendMode::Alpha:
		m_DeviceContext->OMSetBlendState(
			m_BlendState,
			factor,
			0xffffffff);
		//DebugLog("Alpha");
		break;

	case BlendMode::Additive:
		m_DeviceContext->OMSetBlendState(
			m_BlendStateAdditive,
			factor,
			0xffffffff
		);
		break;
	}
}

void Renderer::SetWorldViewProjection2D()
{
	SetViewMatrix(DirectX::XMMatrixIdentity());

	DirectX::XMMATRIX projection =
		DirectX::XMMatrixOrthographicOffCenterLH(
			0.0f, static_cast<float>(Engine::GetScreenWidth()),
			static_cast<float>(Engine::GetScreenHeight()), 0.0f,
			0.0f, 1.0f);

	SetProjectionMatrix(projection);
}

void Renderer::SetProjectionMatrix3D() //カメラのプロジェクション行列を使用することを推奨します
{
	DirectX::XMMATRIX projection;

	projection = DirectX::XMMatrixPerspectiveFovLH(
		DirectX::XMConvertToRadians(45.0f),
		(float)Engine::GetScreenWidth() / Engine::GetScreenHeight(),
		0.1f,
		1000.0f
	);

	SetProjectionMatrix(projection);
}


void Renderer::SetWorldMatrix(DirectX::XMMATRIX WorldMatrix)
{
	DirectX::XMFLOAT4X4 worldf;
	DirectX::XMStoreFloat4x4(&worldf, DirectX::XMMatrixTranspose(WorldMatrix));
	m_DeviceContext->UpdateSubresource(m_WorldBuffer, 0, NULL, &worldf, 0, 0);
}

void Renderer::SetViewMatrix(DirectX::XMMATRIX ViewMatrix)
{
	DirectX::XMFLOAT4X4 viewf;
	DirectX::XMStoreFloat4x4(&viewf, DirectX::XMMatrixTranspose(ViewMatrix));
	m_DeviceContext->UpdateSubresource(m_ViewBuffer, 0, NULL, &viewf, 0, 0);
}

void Renderer::SetProjectionMatrix(DirectX::XMMATRIX ProjectionMatrix)
{
	DirectX::XMFLOAT4X4 projectionf;
	DirectX::XMStoreFloat4x4(&projectionf, DirectX::XMMatrixTranspose(ProjectionMatrix));
	m_DeviceContext->UpdateSubresource(m_ProjectionBuffer, 0, NULL, &projectionf, 0, 0);

}



void Renderer::SetMaterial( MATERIAL Material )
{
	m_DeviceContext->UpdateSubresource( m_MaterialBuffer, 0, NULL, &Material, 0, 0 );
}

void Renderer::SetLight( LIGHT Light )
{
	m_DeviceContext->UpdateSubresource(m_LightBuffer, 0, NULL, &Light, 0, 0);
}

void Renderer::SetSpriteAnimation( SPRITE_ANIMATION animation )
{
	/*DebugLog(("Frame=" + std::to_string(animation.Frame)
			+ " Col=" + std::to_string(animation.Columns)
			+ " Row=" + std::to_string(animation.Rows)).c_str());*/
	m_DeviceContext->UpdateSubresource(m_SpriteAnimationBuffer, 0, NULL, &animation, 0, 0);
}


void Renderer::SetPosterizeLevels(float levels)
{

	POSTERIZE data{};

	data.Levels = levels;

	m_DeviceContext->UpdateSubresource
	(
		m_PosterizeBuffer,
		0,
		nullptr,
		&data,
		0,
		0
	);
}

void Renderer::SetGrayscaleIntensity(float intensity)
{
	GRAYSCALE grayscale{};
	grayscale.Intensity = intensity;

	m_DeviceContext->UpdateSubresource
	(
		m_GrayscaleBuffer,
		0,
		nullptr,
		&grayscale,
		0,
		0
	);

	GetDeviceContext()->PSSetConstantBuffers(8, 1, &m_GrayscaleBuffer);
}

void Renderer::SetRadialBlur(const RADIAL_BLUR& radialBlur)
{
	m_DeviceContext->UpdateSubresource(m_RadialBlurBuffer, 0, nullptr, &radialBlur, 0, 0);
	m_DeviceContext->PSSetConstantBuffers(9, 1, &m_RadialBlurBuffer);
}


void Renderer::SetBackBufferRenderTarget()
{
	RenderTexture::ClearActive();   //画面に直接描くので、RenderTexture はもう描画先ではない

	m_DeviceContext->OMSetRenderTargets
	(
		1,
		&m_RenderTargetView,
		m_DepthStencilView
	);

	D3D11_VIEWPORT viewport{};
	viewport.Width = static_cast<float>(Engine::GetScreenWidth());
	viewport.Height = static_cast<float>(Engine::GetScreenHeight());
	viewport.MinDepth = 0.0f;
	viewport.MaxDepth = 1.0f;
	viewport.TopLeftX = 0.0f;
	viewport.TopLeftY = 0.0f;

	m_DeviceContext->RSSetViewports(1, &viewport);
}






void Renderer::Set2D()
{
	SetWorldMatrix(DirectX::XMMatrixIdentity());
	SetViewMatrix(DirectX::XMMatrixIdentity());

	DirectX::XMMATRIX projection =
		DirectX::XMMatrixOrthographicOffCenterLH(
			0.0f, static_cast<float>(Engine::GetScreenWidth()),
			static_cast<float>(Engine::GetScreenHeight()), 0.0f,
			0.0f, 1.0f);

	SetProjectionMatrix(projection);
}

void Renderer::Set3D()
{
	DirectX::XMMATRIX projection =
		DirectX::XMMatrixPerspectiveFovLH(
			DirectX::XMConvertToRadians(45.0f),
			(float)Engine::GetScreenWidth() / Engine::GetScreenHeight(),
			0.1f,
			1000.0f
		);

	SetProjectionMatrix(projection);
}

void Renderer::CreateVertexShader( ID3D11VertexShader** VertexShader, ID3D11InputLayout** VertexLayout, const char* FileName )
{

	FILE* file;
	long int fsize;

	//ファイル位置確認
	char buf[256]{};

	if (_getcwd(buf, sizeof(buf)) != nullptr)
	{
		OutputDebugStringA("Render > VertexShader > PATH: ");
		OutputDebugStringA(buf);
		OutputDebugStringA("\n");
	}
	else
	{
		OutputDebugStringA("Render > VertexShader > getcwdに失敗しました\n");
	}

	file = fopen(FileName, "rb");
	assert(file);

	fsize = _filelength(_fileno(file));
	unsigned char* buffer = new unsigned char[fsize];
	fread(buffer, fsize, 1, file);
	fclose(file);

	m_Device->CreateVertexShader(buffer, fsize, NULL, VertexShader);


	D3D11_INPUT_ELEMENT_DESC layout[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 4 * 3, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 4 * 6, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 4 * 10, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};
	UINT numElements = ARRAYSIZE(layout);

	m_Device->CreateInputLayout(layout,
		numElements,
		buffer,
		fsize,
		VertexLayout);

	delete[] buffer;
}



void Renderer::CreatePixelShader( ID3D11PixelShader** PixelShader, const char* FileName )
{
	FILE* file;
	long int fsize;

	//ファイル位置確認
	char buf[256]{};

	if (_getcwd(buf, sizeof(buf)) != nullptr)
	{
		OutputDebugStringA("Render > PixelShader > PATH: ");
		OutputDebugStringA(buf);
		OutputDebugStringA("\n");
	}
	else
	{
		OutputDebugStringA("Render > PixelShader > getcwdに失敗しました\n");
	}

	file = fopen(FileName, "rb");
	assert(file);

	fsize = _filelength(_fileno(file));
	unsigned char* buffer = new unsigned char[fsize];
	fread(buffer, fsize, 1, file);
	fclose(file);

	m_Device->CreatePixelShader(buffer, fsize, NULL, PixelShader);

	delete[] buffer;
}



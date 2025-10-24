///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ================
// This file contains the implementation of the `SceneManager` class, which is 
// responsible for managing the preparation and rendering of 3D scenes. It 
// handles textures, materials, lighting configurations, and object rendering.
//
// AUTHOR: Brian Battersby
// INSTITUTION: Southern New Hampshire University (SNHU)
// COURSE: CS-330 Computational Graphics and Visualization
//
// INITIAL VERSION: November 1, 2023
// LAST REVISED: December 1, 2024
//
// RESPONSIBILITIES:
// - Load, bind, and manage textures in OpenGL.
// - Define materials and lighting properties for 3D objects.
// - Manage transformations and shader configurations.
// - Render complex 3D scenes using basic meshes.
//
// NOTE: This implementation leverages external libraries like `stb_image` for 
// texture loading and GLM for matrix and vector operations.
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);


		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/



/***********************************************************
 *  GetRotatedEndPoint()
 *
 *  This Method returns the point opposite of a rotated object's origin.
 *  Useful for creating bends in structures by finding where the end of
 *  a rotated cylinder/segment should be in world space.
 *
 ***********************************************************/
glm::vec3 GetRotatedEndPoint(glm::vec3 start, glm::vec3 rotationDegrees, float length) {
	// Local cylinder initially points straight up along +Y
	glm::vec3 localDir(0.0f, 1.0f, 0.0f);

	// Convert rotation angles from degrees → radians
	float radX = glm::radians(rotationDegrees.x);
	float radY = glm::radians(rotationDegrees.y);
	float radZ = glm::radians(rotationDegrees.z);

	// Build rotation matrices for each axis
	glm::mat4 rotX = glm::rotate(glm::mat4(1.0f), radX, glm::vec3(1, 0, 0));
	glm::mat4 rotY = glm::rotate(glm::mat4(1.0f), radY, glm::vec3(0, 1, 0));
	glm::mat4 rotZ = glm::rotate(glm::mat4(1.0f), radZ, glm::vec3(0, 0, 1));

	// Combine into one rotation matrix (Z * Y * X order)
	glm::mat4 rotation = rotZ * rotY * rotX;

	// Apply rotation to the local direction to get a world direction
	glm::vec3 worldDir = glm::vec3(rotation * glm::vec4(localDir, 0.0f));

	// End point = start position + rotated direction * length
	return start + worldDir * length;
}
/***********************************************************
 *  PrepareLights()
 *
 *  This method is used to prepare the lighting for the scene
 *
 ***********************************************************/
void SceneManager::PrepareLights() {

	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// Directional - Sunlight 
	m_pShaderManager->setVec3Value("directionalLight.direction", -0.6f, -1.0f, -0.2f);   
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.25f, 0.25f, 0.23f);     
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.95f, 0.95f, 0.9f);      
	m_pShaderManager->setVec3Value("directionalLight.specular", 1.0f, 1.0f, 0.95f);      
	m_pShaderManager->setBoolValue("directionalLight.bActive", true);

	// Point - Lamp One (behind and right of camera)
	m_pShaderManager->setVec3Value("pointLights[0].position", 4.0f, 5.0f, -3.0f);        
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.05f, 0.05f, 0.05f);       
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 1.0f, 1.0f, 0.95f);         
	m_pShaderManager->setVec3Value("pointLights[0].specular", 1.0f, 1.0f, 1.0f);         
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);

	// Point - Lamp Two (further right and higher)
	m_pShaderManager->setVec3Value("pointLights[1].position", 7.0f, 8.0f, -2.0f);        
	m_pShaderManager->setVec3Value("pointLights[1].ambient", 0.05f, 0.05f, 0.05f);
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", 0.95f, 0.98f, 1.0f);        
	m_pShaderManager->setVec3Value("pointLights[1].specular", 1.0f, 1.0f, 1.0f);
	m_pShaderManager->setBoolValue("pointLights[1].bActive", true);
}


/***********************************************************
 *  PrepareMaterials()
 *
 *  This method is used to prepare the materials for the scene
 *
 ***********************************************************/
void SceneManager::PrepareMaterials() {

	// Rose Glass (translucent pinkish tint, smooth shine)
	OBJECT_MATERIAL roseGlassMaterial;
	roseGlassMaterial.diffuseColor = glm::vec3(0.8f, 0.4f, 0.5f);   
	roseGlassMaterial.specularColor = glm::vec3(0.9f, 0.9f, 0.95f); 
	roseGlassMaterial.shininess = 200.0f;                           
	roseGlassMaterial.tag = "roseGlass";

	m_objectMaterials.push_back(roseGlassMaterial);

	// Shiny Copper (warm metallic surface)
	OBJECT_MATERIAL shinyCopperMaterial;
	shinyCopperMaterial.diffuseColor = glm::vec3(0.72f, 0.45f, 0.20f); 
	shinyCopperMaterial.specularColor = glm::vec3(0.9f, 0.6f, 0.5f);   
	shinyCopperMaterial.shininess = 100.0f;                            
	shinyCopperMaterial.tag = "shinyCopper";

	m_objectMaterials.push_back(shinyCopperMaterial);

	// Matte Candle (dark matte blue surface)
	OBJECT_MATERIAL matteCandle;
	matteCandle.diffuseColor = glm::vec3(0.05f, 0.1f, 0.25f);    
	matteCandle.specularColor = glm::vec3(0.1f, 0.1f, 0.15f);    
	matteCandle.shininess = 8.0f;                                
	matteCandle.tag = "matteCandle";

	m_objectMaterials.push_back(matteCandle);

	// Shiny Gold (strong reflection, bright yellow tint)
	OBJECT_MATERIAL shinyGoldMaterial;
	shinyGoldMaterial.diffuseColor = glm::vec3(0.75f, 0.6f, 0.05f);   // darker golden base
	shinyGoldMaterial.specularColor = glm::vec3(0.9f, 0.8f, 0.4f);    // slightly muted reflection
	shinyGoldMaterial.shininess = 85.0f;
	shinyGoldMaterial.tag = "shinyGold";

	m_objectMaterials.push_back(shinyGoldMaterial);

	// Coated Wood (glossy varnished brown)
	OBJECT_MATERIAL coatedWoodMaterial;
	coatedWoodMaterial.diffuseColor = glm::vec3(0.3f, 0.15f, 0.05f);  // deeper brown tone
	coatedWoodMaterial.specularColor = glm::vec3(0.25f, 0.18f, 0.1f); // slightly dimmed highlights
	coatedWoodMaterial.shininess = 65.0f;
	coatedWoodMaterial.tag = "coatedWood";

	m_objectMaterials.push_back(coatedWoodMaterial);

	// Rope (non-reflective)
	OBJECT_MATERIAL ropeMaterial;
	ropeMaterial.diffuseColor = glm::vec3(0.6f, 0.5f, 0.35f); 
	ropeMaterial.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	ropeMaterial.shininess = 5.0f;                               
	ropeMaterial.tag = "ropeMat";

	m_objectMaterials.push_back(ropeMaterial);

	// Ebony Wood
	OBJECT_MATERIAL ebonyWoodMaterial;
	ebonyWoodMaterial.diffuseColor = glm::vec3(0.05f, 0.04f, 0.03f);   
	ebonyWoodMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);     
	ebonyWoodMaterial.shininess = 6.0f;                                
	ebonyWoodMaterial.tag = "ebonyWood";

	m_objectMaterials.push_back(ebonyWoodMaterial);

	// Matte Wall (beige / off-white)
	OBJECT_MATERIAL matteWallMaterial;
	matteWallMaterial.diffuseColor = glm::vec3(0.92f, 0.88f, 0.78f);   
	matteWallMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);     
	matteWallMaterial.shininess = 5.0f;                                
	matteWallMaterial.tag = "matteWall";

	m_objectMaterials.push_back(matteWallMaterial);

	// Orange Glass (translucent orangish tint, smooth shine)
	OBJECT_MATERIAL orangeGlassMaterial;
	orangeGlassMaterial.diffuseColor = glm::vec3(0.4f, 0.2f, 0.05f);
	orangeGlassMaterial.specularColor = glm::vec3(0.9f, 0.7f, 0.5f);
	orangeGlassMaterial.shininess = 150.0f;
	orangeGlassMaterial.tag = "orangeGlass";

	m_objectMaterials.push_back(orangeGlassMaterial);
}

/***********************************************************
 *  DrawShape()
 *
 *  This method is used to draw any shape by supplying the
 *  needed transformations (scale, rotation, position) and
 *  color, along with the actual drawing function.
 *
 ***********************************************************/
void SceneManager::DrawShape(
	const glm::vec3& scale,
	const glm::vec3& rotationDegrees,
	const glm::vec3& position,
	std::function<void()> drawFunc
) {

	// Store transformation values (scale, rotation, translation)
	SetTransformations(
		scale,
		rotationDegrees.x,
		rotationDegrees.y,
		rotationDegrees.z,
		position);

	// Execute the shape’s drawing function
	drawFunc();
}


/***********************************************************
 *  GetColor()
 *
 *  Helper function to create normalized RGBA values from
 *  integer RGB input (0–255 range) and float alpha (0.0–1.0).
 *
 ***********************************************************/
glm::vec4 GetColor(int R, int G, int B, float A) {
	// Divide R, G, B by 255.0f to normalize into 0.0–1.0 range
	return glm::vec4(R / 255.0f, G / 255.0f, B / 255.0f, A);
}



/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{

	// Prepare Materials
	PrepareMaterials();

	// Prepare Lighting
	PrepareLights();

	// Load Textures for the Scene

	bool bReturn = CreateGLTexture("textures/lampTexture.png", "lamp");
	bReturn = CreateGLTexture("textures/rosewoodTexture.jpg", "rosewood");
	bReturn = CreateGLTexture("textures/goldTexture.jpg", "gold");
	bReturn = CreateGLTexture("textures/ropeTexture.jpg", "ropeTex");
	

	BindGLTextures();
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadTaperedCylinderMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	glm::vec3 rotationDegrees;
	glm::vec3 positionXYZ;
	glm::vec4 color;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(40.0f, 1.0f, 20.0f);

	// set the XYZ rotation for the mesh
	rotationDegrees = glm::vec3(90.0f, 0.0f, 0.0f);

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 20.0f, -10.0f);

	// Get the proper color values
	color = GetColor(183, 184, 177, 1);
	SetShaderColor(color.r, color.g, color.b, color.a);

	// Set the Material
	SetShaderMaterial("matteWall");

	//Call custom Draw Shape method
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawPlaneMesh(); });

	/****************************************************************/

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// Get the proper color values
	color = GetColor(0, 0, 0, 1);
	SetShaderColor(color.r, color.g, color.b, color.a);

	// Set the Material
	SetShaderMaterial("ebonyWood");

	//Call custom Draw Shape method
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawPlaneMesh(); });

	/****************************************************************/

	// Candle Warmer Base

	// set the scale
	scaleXYZ = glm::vec3(3.0f, 1.5f, 3.2f);

	// Set the rotation
	rotationDegrees = glm::vec3(0.0f, -15.0f, 0.0f);

	// Set the position
	positionXYZ = glm::vec3(10.0f, 0.0f, -2.5f);

	// Get the color
	color = GetColor(72, 56, 60, 1);

	// Set the shader Color
	//SetShaderColor(color.r, color.g, color.b, color.a);

	// Set the texture
	SetShaderTexture("rosewood");

	// Set the Material
	SetShaderMaterial("coatedWood");

	//Draw the mesh
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawCylinderMesh(); });

	/****************************************************************/

	// Candle
	// set the scale
	scaleXYZ = glm::vec3(2.0f, 3.5f, 2.0f);

	// Set the rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// Set the position
	positionXYZ = glm::vec3(10.0f, 1.5f, -2.2f);

	// Get the color
	color = GetColor(68, 84, 103, 1);
	SetShaderColor(color.r, color.g, color.b, color.a);

	// Set the Material
	SetShaderMaterial("matteCandle");

	//Draw the mesh
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawCylinderMesh(); });

	/****************************************************************/

	//*********** Small Vertical Arm**********//

	// Set the scale
	scaleXYZ = glm::vec3(0.2f, 2.5f, 0.2f);

	// set the rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the position
	positionXYZ = glm::vec3(10.7f, 1.5f, -4.6f);

	// Get the color
	color = GetColor(149, 113, 89, 1);
	SetShaderColor(color.r, color.g, color.b, color.a);

	// Set the Material
	SetShaderMaterial("shinyCopper");

	//Draw the mesh
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawCylinderMesh(); });

	/****************************************************************/

	//*********** Leaning Arm**********//

	// set the scale
	scaleXYZ = glm::vec3(0.2f, 5.0f, 0.2f);

	// Set the rotation
	rotationDegrees = glm::vec3(-20.0f, -15.0f, 0.0f);

	// Set the position
	positionXYZ = glm::vec3(10.7f, 3.9f, -4.6f);

	//Draw the mesh
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawCylinderMesh(); });

	/****************************************************************/

	//*********** Large curve **********//

	int N = 30; // Number of segments used to build the curve

	float totalRotationX = 140.0f; // Total bend along the X-axis for this curve
	float deltaX = totalRotationX / N; // Incremental rotation per segment

	// Starting point for the curve based on last shape
	glm::vec3 initialPoint = GetRotatedEndPoint(positionXYZ, rotationDegrees, 5.0f);

	// Base scale for each cylinder segment (thin and uniform)
	scaleXYZ = glm::vec3(0.2f, 0.2f, 0.2f);

	// Reset Y and Z rotation to control the curve’s orientation
	rotationDegrees.y = -15.0f;
	rotationDegrees.z = 0.0f;

	// Build the curve by drawing N connected cylinders
	for (int i = 0; i < N; i++) {
		// Place current segment at the last computed endpoint
		positionXYZ = initialPoint;

		// Draw one cylinder segment
		DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() { m_basicMeshes->DrawCylinderMesh(); });

		// Increment X rotation so the next piece bends further along the curve
		rotationDegrees.x += deltaX;

		// Compute new endpoint for the next segment
		initialPoint = GetRotatedEndPoint(positionXYZ, rotationDegrees, 0.2f);
	}
	/****************************************************************/

	//*********** Small curve **********//

	N = 10; // Fewer segments for the small curve

	totalRotationX = 65.0f; // Smaller bend along the X-axis
	deltaX = totalRotationX / N; // Rotation step per segment

	// Starting point for the curve based on last shape
	initialPoint = GetRotatedEndPoint(positionXYZ, rotationDegrees, 0.2f);

	// Scale is flatter in Y to make a thinner-looking curve
	scaleXYZ = glm::vec3(0.2f, 0.1f, 0.2f);

	// Reset Y and Z rotation again for curve orientation
	rotationDegrees.y = -15.0f;
	rotationDegrees.z = 0.0f;

	// Build the smaller curve with N segments
	for (int i = 0; i < N; i++) {
		// Place current segment at the last computed endpoint
		positionXYZ = initialPoint;

		// Draw one cylinder segment
		DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() { m_basicMeshes->DrawCylinderMesh(); });

		// Increment X rotation for bending effect
		rotationDegrees.x += deltaX;

		// Compute new endpoint for next segment (shorter offset than large curve)
		initialPoint = GetRotatedEndPoint(positionXYZ, rotationDegrees, 0.1f);
	}


	/****************************************************************/

	//*********** Top Cylinder **********//

	// Set scale 
	scaleXYZ = glm::vec3(1.0f, 0.2f, 1.0f);

	// Set rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// Set position
	positionXYZ = glm::vec3(10.1f, 10.5f, -2.3f);

	// Get Color
	color = GetColor(247, 231, 209, 0.5f);
	SetShaderColor(color.r, color.g, color.b, color.a);

	// set the UV scale for the texture
	SetTextureUVScale(2.0f, 2.0f);

	// Set the texture
	SetShaderTexture("lamp");

	// Set the Material
	SetShaderMaterial("roseGlass");

	// Draw Mesh
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawCylinderMesh(); });

	/****************************************************************/

	//*********** Top Dome **********//

	//set scale
	scaleXYZ = glm::vec3(1.8f, 1.5f, 1.8f);

	// set rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// set position
	positionXYZ = glm::vec3(10.1f, 9.2f, -2.3f);

	// set the UV scale for the texture
	SetTextureUVScale(2.0f, 2.0f);

	// draw mesh
	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawSphereMesh(); });

	/****************************************************************/

	//*********** Bottom Dome **********//

	//set scale
	scaleXYZ = glm::vec3(2.0f, 1.2f, 2.0f);

	// set rotation
	rotationDegrees = glm::vec3(180.0f, 0.0f, 0.0f);

	// set position
	positionXYZ = glm::vec3(10.1f, 8.9f, -2.3f);

	// set the UV scale for the texture
	SetTextureUVScale(2.5f, 2.5f);

	// draw mesh
	//DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawHalfSphereMesh(); });

	/****************************************************************/

	//*********** Lips **********//

	int numLips = 8; // Number of lips
	float radius = 1.4f; // Radius of the circle
	glm::vec3 center = glm::vec3(10.1f, 8.1f, -2.3f); // Center of the circle

	// Loop through each "lip" to place it evenly around the circle
	for (int i = 0; i < numLips; i++) {
		// Convert current step into radians to calculate circular placement
		float angle = glm::radians((360.0f / numLips) * i);

		// Compute lip’s position on the circle using polar → Cartesian conversion
		float x = center.x + radius * cos(angle);
		float z = center.z + radius * sin(angle);
		float y = center.y;

		// Assign final position of this lip
		positionXYZ = glm::vec3(x, y, z);

		// Calculate outward pointing direction (from circle center to lip)
		glm::vec3 dir = glm::normalize(positionXYZ - center);

		// Start with a base tilt along the X-axis
		rotationDegrees = glm::vec3(-45.0f, 0.0f, 0.0f);

		// Use atan2 to set Y-axis rotation so lip faces outward correctly
		rotationDegrees.y = glm::degrees(atan2(dir.x, dir.z));

		// Set scaling to stretch the lip into a flat oval-like shape
		scaleXYZ = glm::vec3(0.5f, 0.6f, 0.1f);

		// set the UV scale for the texture
		SetTextureUVScale(0.2f, 0.2f);

		// Finally, draw the lip as a scaled sphere mesh at the computed position and rotation
		DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawSphereMesh(); });
	}


	/****************************************************************/

	// pumkin Candle

	// Candle will use the same texture as the lampshade

	int numSpheres = 3; // Number of spheres to create the pumpkin shape
	float gap = 20.0f; // gap between sphere rotations (otherwise it creates a full sphere)

	// Set the position
	positionXYZ = glm::vec3(4.3f, 1.7f, -0.3f);

	// Set the scale for each sphere
	scaleXYZ = glm::vec3(1.7f, 1.6f, 1.0f);

	// initial rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// Set the material
	SetShaderMaterial("orangeGlass");

	for (int i = 0; i < numSpheres; ++i) // For each sphere needed
	{
		DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawSphereMesh(); }); // Draw the streched sphere

		rotationDegrees.y += (180.0f - gap) / numSpheres; // increment the y rotation
	}

	// pumkin Candle lid

	// Set the position
	positionXYZ = glm::vec3(4.3f, 2.7f, -0.3f);

	// Set the scale
	scaleXYZ = glm::vec3(1.5f, 0.6f, 1.5f);

	// Set the rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawHalfSphereMesh(); }); // Draw the cylinder lid


	/****************************************************************/

	// Mushroom - bottom Stem

	// Set Position
	positionXYZ = glm::vec3(-6.0f, 2.0f, -2.0f);

	// Set the Scale
	scaleXYZ = glm::vec3(1.4f, 2.0f, 1.4f);

	// Set the rotation
	rotationDegrees = glm::vec3(180.0f, 0.0f, 0.0f);

	// Set the texture
	SetShaderTexture("rosewood");

	// Set the UV scale
	SetTextureUVScale(2.0f, 2.0f);

	// Set the material
	SetShaderMaterial("coatedWood");

	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawTaperedCylinderMesh(); }); // Draw the bottom stem base

	// Mushroom -- top Stem
	
	// Set the position
	positionXYZ = glm::vec3(-6.0f, 2.0f, -2.0f);

	// Set the scale
	scaleXYZ = glm::vec3(1.4f, 3.0f, 1.4f);

	// Set the rotation
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// Texture, UV scale, and Material will be the same

	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawTaperedCylinderMesh(); }); // Draw the top stem base
	
	// Mushroom -- top cap

	// Set Position
	positionXYZ = glm::vec3(-6.0f, 4.5f, -2.0f);

	//Set the scale 
	scaleXYZ = glm::vec3(2.0f, 1.5f, 2.0f);

	// Rotation will be the same

	// Set Texture
	SetShaderTexture("gold");

	// Set the UV scale
	SetTextureUVScale(1.0f, 1.0f);

	//Set material
	SetShaderMaterial("shinyGold");

	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawHalfSphereMesh(); }); // Draw the top Cap

	// Mushroom -- bottom cap

	// Set Position
	positionXYZ = glm::vec3(-6.0f, 4.5f, -2.0f);

	//Set the scale 
	scaleXYZ = glm::vec3(2.0f, 0.5f, 2.0f);

	// Rotation will remain the same

	// Texture, UV scale, and Material remain the same

	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawHalfSphereMesh(); }); // Draw the bottom Cap


	//Rope Vase

	//Set position
	positionXYZ = glm::vec3(-10.3f, 0.0f, -5.3f);

	// Set the scale
	scaleXYZ = glm::vec3(3.0f, 10.0f, 3.0f);

	// Rotation will remain 0
	rotationDegrees = glm::vec3(0.0f, 0.0f, 0.0f);

	// Set texture
	SetShaderTexture("ropeTex");

	//Set UV scale
	SetTextureUVScale(4.0f, 4.0f);

	//Set Material
	SetShaderMaterial("ropeMat");

	DrawShape(scaleXYZ, rotationDegrees, positionXYZ, [this]() {m_basicMeshes->DrawCylinderMesh(); }); // Draw the vase

}

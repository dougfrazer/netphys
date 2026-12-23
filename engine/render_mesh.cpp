#include "render_mesh.h"
#include "lib.h"

#include "matrix.h"
#include <vector>
#include "windows.h"

#include <gl/GL.h>
#include <gl/GLU.h>

//-------------------------------------------------------------------------------------------------
// mesh class
//-------------------------------------------------------------------------------------------------
void Mesh::AddTriangle(const vector3& a, const vector3& b, const vector3& c, const vector3& n)
{
    AddVertex(a,n);
    AddVertex(b,n);
    AddVertex(c,n);
}
//-------------------------------------------------------------------------------------------------
void Mesh::AddVertex(const vector3& pos, const vector3& normal)
{
    for (int i = 0; i < m_vertexPos.size(); i++)
    {
        if (m_vertexPos[i] == pos)
        {
            m_indices.push_back(i);
            return;
        }
    }
    int index = (int)m_vertexPos.size();
    m_vertexPos.push_back(pos);
    m_vertexNormals.push_back(normal.normalize());
    m_indices.push_back(index);
}

//-------------------------------------------------------------------------------------------------
// helper functions
//-------------------------------------------------------------------------------------------------
void CreateIcosahadron(float r, int numSubdivisions, Mesh* outMesh)
{
    static const float theta = 26.56505117707799f * PI / 180.0f;

    //
    // Vertices
    // 
    std::vector<vector3> vertexList(12);
    float phi = 0;
    for (int i = 1; i < 6; i++)
    {
		vertexList[i].x = r * cos(theta) * cos(phi);
		vertexList[i].y = r * cos(theta) * sin(phi);
		vertexList[i].z = r * -sin(theta);
        phi += 2 * PI / 5.0;
    }
    phi = 0;
    for (int i = 6; i < 11; i++)
    {
        vertexList[i].x = r * cos(theta) * cos(phi);
        vertexList[i].y = r * cos(theta) * sin(phi);
        vertexList[i].z = r * sin(theta);
        phi += 2 * PI / 5.0;
    }

    // Do the poles
    vertexList[0].x = 0.0;
    vertexList[0].y = 0.0;
    vertexList[0].z = -r;
    vertexList[11].x = 0.0;
    vertexList[11].y = 0.0;
    vertexList[11].z = r;

    struct Triangle
    {
        int x,y,z;
    };
    std::vector<Triangle> indexList(20);
	indexList[0] = { 0, 2, 1 };
	indexList[1] = { 0, 3, 2 };
	indexList[2] = { 0, 4, 3 };
	indexList[3] = { 0, 5, 4 };
	indexList[4] = { 0, 1, 5 };
	indexList[5] = { 1, 2, 7 };
	indexList[6] = { 2, 3, 8 };
	indexList[7] = { 3, 4, 9 };
	indexList[8] = { 4, 5, 10 };
	indexList[9] = { 5, 1, 6 };
	indexList[10] = { 1, 7, 6 };
	indexList[11] = { 2, 8, 7 };
	indexList[12] = { 3, 9, 8 };
	indexList[13] = { 4, 10,9 };
	indexList[14] = { 5, 6, 10 };
	indexList[15] = { 6, 7, 11 };
	indexList[16] = { 7, 8, 11 };
	indexList[17] = { 8, 9, 11 };
	indexList[18] = { 9, 10,11 };
	indexList[19] = { 10,6, 11 };

    for (int i = 1; i < numSubdivisions; i++)
    {
        std::vector<vector3> subdividedVertexList;
        std::vector<Triangle> subdividedIndexList;

        for (int j = 0; j < indexList.size(); j++)
        {
            //  Split the triangle into 4 triangles
            // 
            //     a                 a
            //     *                 *
            //    / \               / \
            //   /   \     -->   x *---* y
            //  /     \           / \ / \
            // *-------*         *---*---*    
            // b       c         b   z   c
            //
            // abc -> axy,xbz,zyx,zcy

            const vector3& a = vertexList[indexList[j].x];
            const vector3& b = vertexList[indexList[j].y];
            const vector3& c = vertexList[indexList[j].z];
            auto midPoint = [&](const vector3& a, const vector3& b)
            {
                return (a + b).normalize() * r;
            };
            vector3 x = midPoint(a,b);
            vector3 y = midPoint(a,c);
            vector3 z = midPoint(b,c);
            
            int index = (int)subdividedVertexList.size();
            subdividedVertexList.push_back(a);
            subdividedVertexList.push_back(x);
            subdividedVertexList.push_back(y);
            subdividedIndexList.push_back({ index, index + 1, index + 2 });

			subdividedVertexList.push_back(x);
			subdividedVertexList.push_back(b);
			subdividedVertexList.push_back(z);
            subdividedIndexList.push_back({ index + 3, index + 4, index + 5 });

			subdividedVertexList.push_back(z);
			subdividedVertexList.push_back(y);
			subdividedVertexList.push_back(x);
            subdividedIndexList.push_back({ index + 6, index + 7, index + 8 });

			subdividedVertexList.push_back(z);
			subdividedVertexList.push_back(c);
			subdividedVertexList.push_back(y);
            subdividedIndexList.push_back({ index + 9, index + 10, index + 11 });
        }

        vertexList = std::move(subdividedVertexList);
        indexList = std::move(subdividedIndexList);
    }

    for (int i = 0; i < vertexList.size(); i++)
    {
        // normal for a sphere centered at zero is the same as its position
        outMesh->AddVertex(vertexList[i], vertexList[i]);
    }
}
static void CreateBoxMesh(float width, float depth, float height, Mesh& outMesh)
{
	const float half_width = width / 2.0f;
	const float half_depth = depth / 2.0f;
	const float half_height = height / 2.0f;

	std::vector<vector3> corners(8);
	corners[0] = { half_width, -half_height, -half_depth };
	corners[1] = { half_width, -half_height,  half_depth };
	corners[2] = { half_width,  half_height, -half_depth };
	corners[3] = { half_width,  half_height,  half_depth };
	corners[4] = { -half_width, -half_height, -half_depth };
	corners[5] = { -half_width, -half_height,  half_depth };
	corners[6] = { -half_width,  half_height, -half_depth };
	corners[7] = { -half_width,  half_height,  half_depth };

	//         
	//        6 *----------------------* 7                          
	//         /|                     /|
	//        / |                    / |
	//       /  | 4                 /  |
	//      /   *------------------/---* 5
	//   2 *----------------------* 3 /   
	//     |  /                   |  /
	//     | /                    | /
	//     |/                     |/
	//   0 *----------------------* 1       
	// 
	//    front        right      back        left         top       bottom
	//   2     3     3     7     7     6     6     2     6     7    0     1
	//   *-----*     *-----*     *-----*     *-----*     *-----*    *-----*
	//   |     |     |     |     |     |     |     |     |     |    |     |
	//   |     |     |     |     |     |     |     |     |     |    |     |
	//   *-----*     *-----*     *-----*     *-----*     *-----*    *-----*
	//   0     1     1     5     5     4     4     0     2     3    4     5

	// front
	outMesh.AddTriangle(corners[0], corners[1], corners[3], Coordinates::GetOut());
    outMesh.AddTriangle(corners[0], corners[3], corners[2], Coordinates::GetOut());
	// right
    outMesh.AddTriangle(corners[1], corners[5], corners[7], Coordinates::GetRight());
    outMesh.AddTriangle(corners[1], corners[7], corners[3], Coordinates::GetRight());
	// back
    outMesh.AddTriangle(corners[5], corners[4], corners[6], Coordinates::GetIn());
    outMesh.AddTriangle(corners[5], corners[6], corners[7], Coordinates::GetIn());
	// left
    outMesh.AddTriangle(corners[4], corners[0], corners[2], Coordinates::GetLeft());
    outMesh.AddTriangle(corners[4], corners[2], corners[6], Coordinates::GetLeft());
	// top
    outMesh.AddTriangle(corners[2], corners[3], corners[7], Coordinates::GetUp());
    outMesh.AddTriangle(corners[2], corners[7], corners[6], Coordinates::GetUp());
	// bottom
    outMesh.AddTriangle(corners[4], corners[5], corners[1], Coordinates::GetDown());
    outMesh.AddTriangle(corners[4], corners[1], corners[0], Coordinates::GetDown());
}
//-------------------------------------------------------------------------------------------------
static int GetGLDrawFromDrawType(DrawType t)
{
    switch (t)
    {
        case DrawType_Triangles: return GL_TRIANGLES;
        case DrawType_WireFrame: return GL_LINES;
    }
    return GL_LINE_STRIP;
}
//-------------------------------------------------------------------------------------------------
void RenderMesh::Draw(const matrix4& t, const DrawParams* params) const
{
	GLfloat modelMatrix[16];
	glGetFloatv(GL_MODELVIEW_MATRIX, modelMatrix);

	glPushMatrix();

	glGetFloatv(GL_MODELVIEW_MATRIX, modelMatrix);

	matrix4 transform = t * matrix4((float*)modelMatrix);

	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf((GLfloat*)&transform);

    glEnable(GL_COLOR_MATERIAL);
    GLfloat* color = (GLfloat*)(&params->color);
    GLenum drawType = GetGLDrawFromDrawType(params->drawType);
	glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
	glVertexPointer(3, GL_FLOAT, 0, &m_mesh.m_vertexPos[0]);
    glNormalPointer(GL_FLOAT, 0, &m_mesh.m_vertexNormals[0]);
    glColor4fv(color);
	if (params->transparent)
	{
		glPushAttrib(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
	}
	glDrawElements(drawType, (GLsizei)m_mesh.m_indices.size(), GL_UNSIGNED_INT, &m_mesh.m_indices[0]);
	if (params->transparent)
	{
		glPopAttrib();
	}
    glDisableClientState(GL_NORMAL_ARRAY);
	glDisableClientState(GL_VERTEX_ARRAY);

	glPopMatrix();
}
void RenderMesh::CreateSphere(float radius)
{
    CreateIcosahadron(radius, 3, &m_mesh);
}
void RenderMesh::CreateBox(float width, float depth, float height)
{
    CreateBoxMesh(width, depth, height, m_mesh);
}

#include "Mesh.h"
#include "sstream"
#include <fstream>
#include "Utilities.h"
#include "Logger.h"
#include "Renderer.h"

Mesh::Mesh(Renderer* render) : mRenderer{render}, mLogger(Logger::getInstance())
{
    //makeTriangle();
    //createBuffers();
}

Mesh::Mesh(Renderer* render, MeshType meshTypeIn, std::string fileNameIn) : mRenderer{render},
            mLogger(Logger::getInstance()), mFileName(fileNameIn)
{
    switch (meshTypeIn)
    {
    case MeshType::TRIANGLE :
        makeTriangle();
        break;
    case MeshType::QUAD :
        makeQuad();
        break;
    case MeshType::OBJ :
        makeObj();
        break;
    case MeshType::VertexData :
        makefromTXT();
        break;
    case MeshType::TCustom :
        //Temporary and hard-coded triangle for testing purposes.
        makeTriangle_Custom();
        break;
    default:
        makeTriangle();
    }

    createBuffers();
}

Mesh::~Mesh()
{
    LOG("Mesh Destructor called");
    // Destroy only if handles are valid - prevents calls on uninitialized / already freed handles
    if (mVertexBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(mRenderer->device, mVertexBuffer, nullptr);
        mVertexBuffer = VK_NULL_HANDLE;
    }
    if (mVertexBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(mRenderer->device, mVertexBufferMemory, nullptr);
        mVertexBufferMemory = VK_NULL_HANDLE;
    }
    if (mIndexBuffer != VK_NULL_HANDLE)
    {
        vkDestroyBuffer(mRenderer->device, mIndexBuffer, nullptr);
        mIndexBuffer = VK_NULL_HANDLE;
    }
    if (mIndexBufferMemory != VK_NULL_HANDLE)
    {
        vkFreeMemory(mRenderer->device, mIndexBufferMemory, nullptr);
        mIndexBufferMemory = VK_NULL_HANDLE;
    }
}

void Mesh::createBuffers()
{
    mRenderer->createVertexBuffer(this);

    // Only create index buffer if we have indices
    if (mIndices.size() > 0)
        mRenderer->createIndexBuffer(this);
}

void Mesh::makeTriangle()
{
    mVertices = {
        {{-0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.f, 1.f}},
        {{0.5f, -0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{0.0f, 0.5f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.0f}}
    };
    mIndices = {
        0, 1, 2
    };
}

void Mesh::makeTriangle_Custom()
{
    mVertices = {
        {{0.f, 0.f, 0.f}, {0.0f, 0.0f, 1.0f}, {0.f, 1.f}},
        {{30.f, 0.f, 0.f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{0.0f, 5.0f, 30.0f}, {0.0f, 0.0f, 1.0f}, {0.5f, 0.0f}}
    };
    mIndices = {
        0, 1, 2, 2, 1, 0
    };
}


void Mesh::makeQuad()
{
    // Second parameter is now the surface normal!
    mVertices = {
        {{-0.5f, -0.5f, 0.f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
        {{0.5f, -0.5f, 0.f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
        {{0.5f, 0.5f, 0.f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
        {{-0.5f, 0.5f, 0.f}, {0.0f, 0.0f, 1.0f}, {0.0f, 0.0f}}
    };

    mIndices = {
        0, 1, 2, 2, 3, 0
    };
}




///Triangulates point cloud into mesh. Long and takes very long time. Keep GridResolution low or suffer long processing times.
void Mesh::     TriangulateFromPoints(float GridResolution){
    double xMin, xMax;
    double yMin, yMax;

    float GridOffsetRatio = 0.0f; //Set this to 0.5 to center the grid properly on the grid centers. I prefer 0.0 as it keeps the center of the mesh at (0.0, 0.0)



    //set to first. most useful.

    //NOTE: In setting up the mesh previously, I swap Y and Z from the source file. The lazy solution here is just reading all information for Y from the Z. Apologies
    //if it makes the code less readable.

    xMin =  mVertices[0].position.z; xMax = mVertices[0].position.z;
    yMin = mVertices[0].position.z; yMax =  mVertices[0].position.z;

    //Find max values with basic search.

    for(Vertex i : mVertices){
        if(i.position.x < xMin) {
            xMin = i.position.x;
        }
        if(i.position.x > xMax) {
            xMax = i.position.x;
        }
        if(i.position.y < yMin) {
            yMin = i.position.z;
        }
        if(i.position.y > yMax) {
            yMax = i.position.z;
        }
    }

    mXMin = xMin;
    mYMin = yMin;

    //find number of grids. might be a slow way to go about it, but I don't want to deal with rounding errors.
    int ix = 1, iy = 1; //at least 1, I think.
    {
        float x = xMin;
        while(x < xMax){
            ix++;
            x += GridResolution;
        }
    }
    {
        float y = yMin;
        while(y < yMax){
            iy++;
            y += GridResolution;
        }
    }

    //Set class variables for other functions.
    mSizeX = GridResolution * ix - xMin;
    mSizeY = GridResolution * iy - yMin;

    mVertsX = ix;
    mVertsY = iy;

    // for grid values. 3D vector.
    std::vector<std::vector<std::vector<glm::vec3>>> VertexGroupings; // Used to save which grid cell a point is in.
    std::vector<std::vector<glm::vec3>> TempVertexGrid; // Used to store values for calculating normals more readily.

     //Initialize to max length. Basically, I'm doing this because I don't want to deal with index arithmetic later.
    for(int i = 0; i < ix; i++){
        VertexGroupings.push_back(std::vector<std::vector<glm::vec3>>());
        TempVertexGrid.push_back(std::vector<glm::vec3>());
        for(int j = 0; j < iy; j++){
            VertexGroupings[i].push_back(std::vector<glm::vec3>());
            TempVertexGrid[i].push_back(glm::vec3());
        }
    }



     //Organizing is effectively O(n^2)... Please keep the distance between points to 3 or above or it will take minutes.
    int counter = 0;
    for(Vertex iVertex : mVertices){
        if(counter % 20000 == 1) LOGP("Processing. %f done.", (float)counter/(float)mVertices.size() * 100.f); // Progress messages for debugging/managing patience.
        for(int i = 0; i < ix; i++){
            for(int j = 0; j < iy; j++){ //får får ikke får, får får lam.
                if(
                    iVertex.position.x > xMin + GridResolution * i
                    && iVertex.position.x < xMin + GridResolution * (i+1)
                    && iVertex.position.z > yMin + GridResolution * j
                    && iVertex.position.z < yMin + GridResolution * (j+1)
                ){
                    VertexGroupings[i][j].push_back(glm::vec3(iVertex.position.x, iVertex.position.y, iVertex.position.z));
                    break;
                }
            }
        }
        counter++;
    }

    //make averages and and push final vector.

    std::vector<glm::vec3> tempVertices;
    std::vector<glm::vec2> tempUV;
    std::vector<glm::vec3> tempNormal;
    std::vector<bool> isVertexGroupEmpty;



    float cumulative_y = 0;
    int sum = 0;

    for(int i = 0; i < ix -1; i++){
        for(int j = 0; j < iy -1; j++){
            cumulative_y = 0;
            sum = 0;
            for(glm::vec3 V : VertexGroupings[i][j]){
                cumulative_y += V.y;
                sum++;
            }
            //Create vertex.
            tempVertices.push_back(
                {
                 ((float)i+GridOffsetRatio) * GridResolution, //The 0.5 adds an offset to the grid.
                    cumulative_y / (float)sum,
                    ((float)j + GridOffsetRatio) * GridResolution
                }
            );
            TempVertexGrid[i][j] = {
                                    ((float)i+GridOffsetRatio) * GridResolution, //The 0.5 adds an offset to the grid.
                                    cumulative_y / (float)sum,
                                    ((float)j + GridOffsetRatio) * GridResolution
            };

            //Set vertex UVs.
            tempUV.push_back(glm::vec2(i / ix, j / iy)); // stretch texture over entire grid.


            //Check if no lidar data in the grid coordinate. We are calculating the values afterwards. This should exclude cases where the height is actually zero for any reason.
            sum == 0 ? isVertexGroupEmpty.push_back(true) : isVertexGroupEmpty.push_back(false);


             LOGP("Created point in %i of %i, %i of %i. cumulative y = %f. %i points.", i, ix, j, iy, cumulative_y, sum);
        }
    }


    //Calculating normals.
    for(int i = 0; i < ix -1; i++){
        for(int j = 0; j < iy -1; j++){
            glm::vec3 Normal;
            if(i > 0 && i < ix - 2 && j > 0 & j < iy - 2){ // Avoids edges.
                //We need 5 nearby points to calculate the normals of the 4 nearby triangles to calculate the normals of this vertex.
                glm::vec3 P1 = TempVertexGrid[i][j];
                glm::vec3 P2 = TempVertexGrid[i+1][j];;
                glm::vec3 P3 = TempVertexGrid[i][j+1];;
                glm::vec3 P4 = TempVertexGrid[i-1][j];;
                glm::vec3 P5 = TempVertexGrid[i][j-1];;

                //t1
                glm::vec3 v12 = P2 - P1;
                glm::vec3 v23 = P3 - P2;
                //t2
                glm::vec3 v13 = P3 - P1;
                glm::vec3 v34 = P4 - P3;
                //t3
                glm::vec3 v14 = P4 - P1;
                glm::vec3 v45 = P5 - P4;
                //t4
                glm::vec3 v15 = P5 - P1;
                glm::vec3 v52 = P2 - P5;


                glm::vec3 n1 = glm::cross(glm::vec3(v12), glm::vec3(v23));
                glm::vec3 n2 = glm::cross(glm::vec3(v13), glm::vec3(v34));
                glm::vec3 n3 = glm::cross(glm::vec3(v14), glm::vec3(v45));
                glm::vec3 n4 = glm::cross(glm::vec3(v15), glm::vec3(v52));

                Normal = n1 + n2 + n3 + n4;
                Normal = glm::normalize(Normal) * -1.f;

            } else Normal = {0.f, 1.f, 0.f}; // There are better ways of handling edge cases but it requires something like 8 if/else statements.

            tempNormal.push_back(Normal);
        }
    }
    //Used for bounds checking.
    int ColumnSize = iy;
    int Column = 0;
    int ColumnPosition = 0;

    //Filling holes.

    //For LAS files with huge gaps in the data, this would ideally be done in a while-loop until every hole is filled from the edges.
    //For the data used in this assignment, this is unnecessary at a reasonable scale.


    for (int i = 0; i < isVertexGroupEmpty.size(); i++){
        if(isVertexGroupEmpty[i] == true){




            cumulative_y = 0;
            sum = 0;

            if(Column > 1 && !isVertexGroupEmpty[i-ColumnSize]){
                cumulative_y += tempVertices[i-ColumnSize].y;
                sum++;
            }
            if(Column < ix - 1 && !isVertexGroupEmpty[i+ColumnSize]){
                cumulative_y += tempVertices[i+ColumnSize].y;
                sum++;
            }
            if(ColumnPosition > 1 && !isVertexGroupEmpty[i-1]){
                cumulative_y += tempVertices[i-1].y;
                sum++;
            }
            if(ColumnPosition < ColumnSize + 1 && !isVertexGroupEmpty[i+1]){
                cumulative_y += tempVertices[i+1].y;
                sum++;
            }





            tempVertices[i].y = cumulative_y / sum;

            LOGP("Interpolated point in %i of %i, %i of %i. cumulative y = %f. %i points.", Column, ix, ColumnPosition, iy, cumulative_y, sum);
        }
        if (ColumnPosition == ColumnSize - 1){
            ColumnPosition = 0;
            Column++;
        } else {
            ColumnPosition++;
        }
    }



    mVertices.clear();

    //Push vertex data.
    for(int i = 0; i < tempVertices.size(); i++){
        mVertices.push_back({tempVertices[i], tempNormal[i], tempUV[i]});
    }

    //Create index data.
    int tempIndex = 0;
     for(int i = 0; i < ix - 2; i++){
         for(int j = 0; j < iy - 2 ; j++){


             if((tempIndex + 1) % (iy  - 1) != 0 && (tempIndex + iy) < ( ix - 2) * iy) { // Should remove lines that shouldn't be there. Unsure if it removes lines that SHOULD be there, but frankly I am beyond caring.

                mIndices.push_back(tempIndex);
                mIndices.push_back(tempIndex +1);
                mIndices.push_back(tempIndex + iy);

                mIndices.push_back(tempIndex);
                mIndices.push_back(tempIndex + iy );
                mIndices.push_back(tempIndex + iy - 1);

             }

             tempIndex++;
         }
     }
}

void Mesh::makeObj()
{
    std::ifstream fileIn;
    fileIn.open( PATH + "Assets/" + mFileName, std::ifstream::in);
    if(!fileIn)
    {
        LOGE("ERROR: Could not load mesh!");
        LOGP("     Could not open file for reading: %s", mFileName.c_str());
        LOGW("     Making default triangle instead");
        makeTriangle();
    }

    std::string oneLine;
    std::string oneWord;
    std::vector<glm::vec3> tempVertices;
    std::vector<glm::vec3> tempNormals;
    std::vector<glm::vec2> tempUVs;

    unsigned int temp_index = 0;
    while(std::getline(fileIn,oneLine))
    {
        std::stringstream sStream;
        sStream << oneLine;
        oneWord = "";
        sStream >> oneWord;
        if(oneWord == "#")  // comment
            continue;

        if (oneWord == "")  // empty line
            continue;

        if(oneWord == "v")  // vertex
        {
            glm::vec3 tempVertex;
            sStream >> oneWord;
            tempVertex.x = std::stof(oneWord);
            sStream >>oneWord;
            tempVertex.y = std::stof(oneWord);
            sStream >>oneWord;
            tempVertex.z = std::stof(oneWord);
            tempVertices.push_back(tempVertex);

            continue;
        }
        if(oneWord == "vt") // uv coordinate
        {
            glm::vec2 tempUV;
            sStream >> oneWord;
            tempUV.x = std::stof(oneWord);
            sStream >> oneWord;
            tempUV.y = std::stof(oneWord);
            tempUVs.push_back(tempUV);

            continue;
        }
        if(oneWord == "vn") // normal
        {
            glm::vec3 tempNormal;
            sStream >> oneWord;
            tempNormal.x = std::stof(oneWord);
            sStream >> oneWord;
            tempNormal.y = std::stof(oneWord);
            sStream >> oneWord;
            tempNormal.z = std::stof(oneWord);
            tempNormals.push_back(tempNormal);

            continue;
        }
        if(oneWord == "f")  // face
        {
            int index, normal, uv;
            for(int i = 0; i<3; i++)
            {
                sStream >> oneWord;
                std::stringstream tempWord(oneWord);
                std::string segment;
                std::vector<std::string> segmentArray;

                while(std::getline(tempWord, segment, '/'))
                    segmentArray.push_back(segment);

                index =std::stoi(segmentArray[0]);

                if(segmentArray[1] !="")
                    uv = std::stoi(segmentArray[1]);
                else
                    uv = 0;

                normal = std::stoi(segmentArray[2]);

                // obj indexes starts at 1, C++ starts at 0
                index--;
                uv--;
                normal--;

                if(uv > -1)
                {
                    Vertex tempVertex{tempVertices[index],tempNormals[normal] ,tempUVs[uv]};
                    mVertices.push_back(tempVertex);
                }
                else
                {
                    Vertex tempVertex{tempVertices[index],tempNormals[normal] ,glm::vec2{0,0}};
                    mVertices.push_back(tempVertex);
                }

                mIndices.push_back(temp_index++);
            }
            continue;
        }
    }
    fileIn.close();

    LOGP("obj file %s made into a mesh!", mFileName.c_str());
}

void Mesh::makefromTXT()
{
    std::ifstream fileIn;
    fileIn.open( PATH + "../data/VertexData.txt", std::ifstream::in);
    if(!fileIn)
    {
        LOGE("ERROR: Could not load mesh!");
        LOGP("     Could not open file for reading: %s", mFileName.c_str());
        LOGW("     Making default triangle instead");
        makeTriangle();
    }

    std::string oneLine;
    std::string oneWord;
    std::string x;
    std::string y;
    std::string z;
    std::vector<glm::vec3> tempVertices;
    glm::vec3 tempNormals = glm::vec3{0.f,0.f,0.f};
    glm::vec2 tempUVs = glm::vec2{0.f,0.f};

    std::getline(fileIn, oneLine);
    int index = std::stoi(oneLine);
    LOGP("  Opening text. %i lines.", index);
    mVertices.resize(index);

    float offset_x = 0.f;
    float offset_y = 0.f;
    float offset_z = 0.f;

    unsigned int temp_index = 0;
    while(std::getline(fileIn,oneLine)){
        std::stringstream sStream;

        sStream << oneLine;
        oneWord = "";
        sStream >> x;
        float xf = std::stof(x, nullptr);
        sStream >> y;
        float yf = std::stof(y, nullptr);
        sStream >> z;
        float zf = std::stof(z, nullptr);

        if(temp_index == 0){
            offset_x = xf;
            offset_y = yf;
        }

        tempVertices.push_back(glm::vec3{xf - offset_x, zf, yf - offset_y});

        if (temp_index % 100000 == 1){
            LOGP("point text. %i lines. %f, %f, %f %s", temp_index, xf, yf, zf, oneWord.c_str());
        }

        mVertices.push_back({tempVertices[temp_index],tempNormals ,tempUVs});

        temp_index++;
    }
    //Comment this line out and change the render type to points to show point cloud.

    TriangulateFromPoints(mTriangulationScale); //Replaces the vertex list with a triangulated mesh.

    fileIn.close();

    LOGP("text file %s made into a mesh!", mFileName.c_str());
}


float Mesh::heightAtPoint(const glm::vec2& point) // Rewritten from game engine.
{
    if (mVertices.empty())
        return 0.0f;
    int x{-1}; int y{-1};


    //Find square.


    float GridResolution = mTriangulationScale;



    x = std::floor(point.x / GridResolution);
    y = std::floor(point.y / GridResolution);



    if(x < 0 || y < 0 || x >= mVertsX || y >= mVertsY) return 0.f;


    // Indices of the square's vertices
    uint32_t p1 = x * (mVertsY - 1) + y;
    uint32_t p2 = x * (mVertsY - 1) + y+ 1;
    uint32_t p3 = (x + 1) * (mVertsY - 1) + y;
    uint32_t p4 = (x + 1) * (mVertsY - 1) + y + 1;

    // Build triangle vertex positions in the same local coordinate space (x,z)
    glm::vec2 p1p = glm::vec2(mVertices[p1].position.x, mVertices[p1].position.z);
    glm::vec2 p2p = glm::vec2(mVertices[p2].position.x, mVertices[p2].position.z);
    glm::vec2 p3p = glm::vec2(mVertices[p3].position.x, mVertices[p3].position.z);
    glm::vec2 p4p = glm::vec2(mVertices[p4].position.x, mVertices[p4].position.z);




    // First triangle: topLeft, bottomLeft, topRight
    glm::vec3 baryc = barycentricCoordinates(p1p, p2p, p3p, point);

    if (baryc.x >= 0.0f && baryc.y >= 0.0f && baryc.z >= 0.0f)
    {
        //LOGP("BARYC1: %f, %f, %f", baryc.x, baryc.y, baryc.z);
        return baryc.x * mVertices[p1].position.y + baryc.y * mVertices[p2].position.y + baryc.z * mVertices[p3].position.y;
    }

    // Second triangle: bottomLeft, bottomRight, topRight
    baryc = barycentricCoordinates(p2p, p4p, p3p, point);

    if (baryc.x >= 0.0f && baryc.y >= 0.0f && baryc.z >= 0.0f)
    {
        //LOGP("BARYC2: %f, %f, %f", baryc.x, baryc.y, baryc.z);
        return baryc.x * mVertices[p2].position.y + baryc.y * mVertices[p4].position.y + baryc.z * mVertices[p3].position.y;
    }

    // Not inside either triangle (shouldn't happen if point inside grid), return 0
    return 0.0f;
}

glm::vec3 Mesh::NormalAtPoint(const glm::vec2& point) // Rewritten from game engine.
{
    if (mVertices.empty())
        return glm::vec3(0.f,0.f,0.f);


    int x{-1}; int y{-1};


    //Find square.


    float GridResolution = mTriangulationScale;



    x = std::floor(point.x / GridResolution);
    y = std::floor(point.y / GridResolution);

    if(x < 0 || y < 0 || x >= mVertsX || y >= mVertsY) return glm::vec3(NULL);

    // Indices of the square's vertices
    uint32_t p1 = x * (mVertsY - 1) + y;
    uint32_t p2 = x * (mVertsY - 1) + y+ 1;
    uint32_t p3 = (x + 1) * (mVertsY - 1) + y;
    uint32_t p4 = (x + 1) * (mVertsY - 1) + y + 1;

    // Build triangle vertex positions in the same local coordinate space (x,z)
    glm::vec2 p1p = glm::vec2(mVertices[p1].position.x, mVertices[p1].position.z);
    glm::vec2 p2p = glm::vec2(mVertices[p2].position.x, mVertices[p2].position.z);
    glm::vec2 p3p = glm::vec2(mVertices[p3].position.x, mVertices[p3].position.z);
    glm::vec2 p4p = glm::vec2(mVertices[p4].position.x, mVertices[p4].position.z);


    // First triangle: topLeft, bottomLeft, topRight
    glm::vec3 baryc = barycentricCoordinates(p1p, p2p, p3p, point);


    glm::vec3 n;

    if (baryc.x >= 0.0f && baryc.y >= 0.0f && baryc.z >= 0.0f)
    {
        glm::vec3 p1p2 = mVertices[p2].position - mVertices[p1].position;
        glm::vec3 p2p3 = mVertices[p3].position - mVertices[p2].position;

        n = glm::cross(p1p2, p2p3);
        n = glm::normalize(n);

        return n;

    }

    // Second triangle: bottomLeft, bottomRight, topRight
    baryc = barycentricCoordinates(p2p, p4p, p3p, point);

    if (baryc.x >= 0.0f && baryc.y >= 0.0f && baryc.z >= 0.0f)
    {
        glm::vec3 p3p4 = mVertices[p4].position - mVertices[p3].position;
        glm::vec3 p4p2 = mVertices[p2].position - mVertices[p4].position;

        n = glm::cross(p3p4, p4p2);
        n = glm::normalize(n);

        return n;
    }

    // Not inside either triangle (shouldn't happen if point inside grid), return 0
    return glm::vec3(NULL);
}



glm::vec3 Mesh::barycentricCoordinates(const glm::vec2& p1, const glm::vec2& p2, const glm::vec2& p3,
                                          glm::vec2 testPoint)
{
    // The testPoint in is the point we want to find the barycentric coordinates of,
    // with respect to the triangle defined by p1, p2, and p3.

    // Compute the area of the whole triangle (p1, p2, p3) using the cross product method
    glm::vec2 p12 = p2 - p1;
    glm::vec2 p13 = p3 - p1;
    glm::vec3 n = glm::cross(glm::vec3(p12, 0.0f), glm::vec3(p13, 0.0f)); // p12 ^ p13;
    float areal_123 = n.z; //  Need to keep the sign here - lenght gives absolute value - n.length(); // double area

    glm::vec3 baryc; // for return. Remember

    // Compute the area of the sub-triangles formed by the testPoint and each edge of the triangle,
    // u
    glm::vec2 p = p2 - testPoint; // *this;
    glm::vec2 q = p3 - testPoint; // *this;
    n = glm::cross(glm::vec3(p, 0.0f), glm::vec3(q, 0.0f)); //p ^ q;
    baryc.x = n.z / areal_123;
    // v
    p = p3 - testPoint; // *this;
    q = p1 - testPoint; //*this;
    n = glm::cross(glm::vec3(p, 0.0f), glm::vec3(q, 0.0f)); // p ^ q;
    baryc.y = n.z / areal_123;
    // w
    p = p1 - testPoint; //*this;
    q = p2 - testPoint; //*this;
    n = glm::cross(glm::vec3(p, 0.0f), glm::vec3(q, 0.0f));  //p ^ q;
    baryc.z = n.z / areal_123;
    return baryc;
}

int findKnotInterval(float x, int n, std::vector<int> t) {
    int my = n-1; // index of last control point
    while (x < t[my])
        my--;
    return my;
}


class QuadraticBSpline {
public:


    glm::vec3 ControlPoints[4][4];
    std::vector<int> u = {0,0,0,1,2,2,2};
    std::vector<int> v = {0,0,0,1,1,1};


    //just a slope for now.
    QuadraticBSpline(){
        for(int i = 0; i < 4; i++){
            for(int j = 0; j < 4; j++){
                ControlPoints[i][j] = { i, j, i };
            }
        }

    }


    int m = 0;
    int n = 16;

    float CalculateValue(float x, float y){

        float f;
        for(int i = 0; i < m - 1; i++){
            for(int j = 0; j < n - 1; i++){

            }
        }

        return f;
    }

};


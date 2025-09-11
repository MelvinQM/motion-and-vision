#define EFFECTOR_POS 5     // THIS CHAIN HAS 5 LINKS
#define MAX_IK_TRIES 100   // TIMES THROUGH THE CCD LOOP
#define IK_POS_THRESH 1.0f // THRESHOLD FOR SUCCESS
///////////////////////////////////////////////////////////////////////////////
// Procedure: ComputeCCDLink
// Purpose: Compute an IK Solution to an end effector position
// Arguments: End Target (x,y)
// Returns: TRUE if a solution exists, FALSE if the position isn't in reach
///////////////////////////////////////////////////////////////////////////////
BOOL COGLView::ComputeCCDLink(CPoint endPos)
{
    /// Local Variables ///////////////////////////////////////////////////////////
    tVector rootPos, curEnd, desiredEnd, targetVector, curVector, crossResult;
    double cosAngle, turnAngle, turnDeg;
    int link, tries;
    ///////////////////////////////////////////////////////////////////////////////
    // START AT THE LAST LINK IN THE CHAIN
    link = EFFECTOR_POS - 1;
    tries = 0; // LOOP COUNTER SO I KNOW WHEN TO QUIT
    do
    {
        // THE COORDS OF THE X,Y,Z POSITION OF THE ROOT OF THIS BONE IS IN THE MATRIX
        // TRANSLATION PART WHICH IS IN THE 12,13,14 POSITION OF THE MATRIX
        rootPos.x = m_Link[link].matrix.m[12];
        rootPos.y = m_Link[link].matrix.m[13];
        rootPos.z = m_Link[link].matrix.m[14];
        // POSITION OF THE END EFFECTOR
        curEnd.x = m_Link[EFFECTOR_POS].matrix.m[12];
        curEnd.y = m_Link[EFFECTOR_POS].matrix.m[13];
        curEnd.z = m_Link[EFFECTOR_POS].matrix.m[14];
        // DESIRED END EFFECTOR POSITION
        desiredEnd.x = endPos.x;
        desiredEnd.y = endPos.y;
        desiredEnd.z = 0.0f; // ONLY DOING 2D NOW
        // SEE IF I AM ALREADY CLOSE ENOUGH
        if (VectorSquaredDistance(&curEnd, &desiredEnd) > IK_POS_THRESH)
        {
            // CREATE THE VECTOR TO THE CURRENT EFFECTOR POS
            curVector.x = curEnd.x - rootPos.x;
            curVector.y = curEnd.y - rootPos.y;
            curVector.z = curEnd.z - rootPos.z;
            // CREATE THE DESIRED EFFECTOR POSITION VECTOR
            targetVector.x = endPos.x - rootPos.x;
            targetVector.y = endPos.y - rootPos.y;
            targetVector.z = 0.0f; // ONLY DOING 2D NOW
            // NORMALIZE THE VECTORS (EXPENSIVE, REQUIRES A SQRT)
            NormalizeVector(&curVector);
            NormalizeVector(&targetVector);
            // THE DOT PRODUCT GIVES ME THE COSINE OF THE DESIRED ANGLE
            cosAngle = DotProduct(&targetVector, &curVector);
            // IF THE DOT PRODUCT RETURNS 1.0, I DON'T NEED TO ROTATE AS IT IS 0 DEGREES
            if (cosAngle < 0.99999)
            {
                // USE THE CROSS PRODUCT TO CHECK WHICH WAY TO ROTATE
                CrossProduct(&targetVector, &curVector, &crossResult);
                if (crossResult.z > 0.0f) // IF THE Z ELEMENT IS POSITIVE, ROTATE CLOCKWISE
                {
                                    turnAngle = acos((float)cosAngle); // GET THE ANGLE
                                    turnDeg = RADTODEG(turnAngle);     // COVERT TO DEGREES
                                    // DAMPING
                                    if (m_Damping && turnDeg > m_Link[link].damp_width)
                                        turnDeg = m_Link[link].damp_width;
                                    m_Link[link].rot.z -= (float)turnDeg; // ACTUALLY TURN THE LINK
                                    // DOF RESTRICTIONS
                                    if (m_DOF_Restrict &&
                                        m_Link[link].rot.z < (float)m_Link[link].min_rz)
                                        m_Link[link].rot.z = (float)m_Link[link].min_rz;
                }
                else if (crossResult.z < 0.0f) // ROTATE COUNTER CLOCKWISE
                {
                                    turnAngle = acos((float)cosAngle);
                                    turnDeg = RADTODEG(turnAngle);
                                    // DAMPING
                                    if (m_Damping && turnDeg > m_Link[link].damp_width)
                                        turnDeg = m_Link[link].damp_width;
                                    m_Link[link].rot.z += (float)turnDeg; // ACTUALLY TURN THE LINK
                                    // DOF RESTRICTIONS
                                    if (m_DOF_Restrict &&
                                        m_Link[link].rot.z > (float)m_Link[link].max_rz)
                                        m_Link[link].rot.z = (float)m_Link[link].max_rz;
                }
                // RECALC ALL THE MATRICES WITHOUT DRAWING ANYTHING
                drawScene(FALSE); // CHANGE THIS TO TRUE IF YOU WANT TO SEE THE ITERATION
                            }
                            if (--link < 0)
                                link = EFFECTOR_POS - 1; // START OF THE CHAIN, RESTART
                        }
                        // QUIT IF I AM CLOSE ENOUGH OR BEEN RUNNING LONG ENOUGH
                    } while (tries++ < MAX_IK_TRIES &&
                            VectorSquaredDistance(&curEnd, &desiredEnd) > IK_POS_THRESH);
                    return TRUE;
}
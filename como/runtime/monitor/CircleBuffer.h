//=========================================================================
// Copyright (C) 2022 The C++ Component Model(COMO) Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.
//=========================================================================

// https://www.cnblogs.com/-citywall123/p/12858865.html

#ifndef __CIRCLE_BUFFER_H__
#define __CIRCLE_BUFFER_H__

#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "comotypes.h"
#include "mutex.h"

namespace como {

#define ECode_CircleBuffer(circleBuf)  circleBuf->ec

/**
 * (1) A reasonable state is that there is always more than half of the space here,
 * so that the writing speed can be guaranteed. Because normal control logic is
 * the most important, monitor is an auxiliary means.
 *
 * (2) Discard the old data so that the new data can be saved in time.
 *
 * (3) CircleBuffer must not be full, and if the content to be written is just
 * enough to fit in CircleBuffer, the buffer will be DiscardedRead() first.
 */
template<typename T>
class CircleBuffer
{
public:
    CircleBuffer(size_t size)
    {
        m_nBufSize = size;
        m_nReadPos = 0;
        m_nWritePos = 0;
        m_bEmpty = true;
        m_bFull = false;

        m_pBuf = new T[m_nBufSize];
        if (nullptr == m_pBuf) {
            ec = E_OUT_OF_MEMORY_ERROR;
        }
        else {
            ec = NOERROR;
        }

        m_Lock = new Mutex(true);
    }

    ~CircleBuffer()
    {
        if (nullptr != m_pBuf) {
            delete[] m_pBuf;
        }

        if (nullptr != m_Lock) {
            delete m_Lock;
        }
    }

    /**
     * The two of them answer about the same moment as everything else does:
     * under the lock, or not at all. What they say is decided by the writing
     * and the reading - emptiness is given up at the top of Write(), fullness
     * at the top of Read() - and an answer taken while one of those is halfway
     * through is an answer about a buffer that stands nowhere: its length is
     * asked of the two positions and of these two together, and the four are
     * only ever moved in step.
     *
     * The lock is a recursive one, so asking from inside another of these is
     * asking for nothing that is not already held.
     */
    bool isFull()
    {
        Mutex::AutoLock lock(m_Lock);

        return m_bFull;
    }

    bool isEmpty()
    {
        Mutex::AutoLock lock(m_Lock);

        return m_bEmpty;
    }

    void Clear()
    {
        /**
         * The four things that say what is in it are moved together, or not at
         * all. Left unlocked, a Write() or a Read() that comes in between two
         * of them moves them again from what it saw, and what is left is a
         * buffer that cannot be: a write position that is not at the beginning
         * of an empty one, whose length is then made of bytes of a place that
         * nobody wrote into, and those are the bytes that come out of it.
         *
         * The lock is a recursive one, so this is no different from the inside
         * of Write() asking for it as well.
         */
        Mutex::AutoLock lock(m_Lock);

        m_nReadPos = 0;
        m_nWritePos = 0;
        m_bEmpty = true;
        m_bFull = false;
    }

    int GetLength()
    {
        Mutex::AutoLock lock(m_Lock);

        if (m_bEmpty) {
            return 0;
        }
        else if (m_bFull) {
            return m_nBufSize;
        }
        else if (m_nReadPos < m_nWritePos) {
            return m_nWritePos - m_nReadPos;
        }
        else {
            return m_nBufSize - m_nReadPos + m_nWritePos;
        }
    }

    /**
     * Write data to the CircleBuffer. If the remaining space in the CircleBuffer
     * is insufficient, give up some data in the CircleBuffer to make room for
     * new content.
     */
    int Write(const T* buf, int count)
    {
        Mutex::AutoLock lock(m_Lock);

        // Only data less than half the capacity can be written
        if ((count <= 0) || ((count + count) >= m_nBufSize)) {
            return 0;
        }

        // GetLength() first
        unsigned int length;
        if (m_bEmpty) {
            length = 0;
        }
        else if (m_bFull) {
            length = m_nBufSize;
        }
        else if (m_nReadPos < m_nWritePos) {
            length = m_nWritePos - m_nReadPos;
        }
        else {
            length = m_nBufSize - m_nReadPos + m_nWritePos;
        }

        if ((m_nBufSize - length) <= count) {
            // clear some buffer to hold new content
            if (DiscardedRead(count) < count) {
                return 0;
            }
        }

        m_bEmpty = false;

        // When the buffer is empty
        if (m_nReadPos == m_nWritePos) {
            /* memory model
                    (empty)      m_nReadPos                (empty)
             |-----------------------|-----------------------------------------|
                                 m_nWritePos                             m_nBufSize
             */
            // Calculate the remaining writable space
            int leftcount = m_nBufSize - m_nWritePos;
            if (leftcount > count) {
                memcpy(m_pBuf + m_nWritePos, buf, count);
                // Move tail position
                m_nWritePos += count;
                m_bFull = false;
                return count;
            }
            else {
                // Put the data that can be put into the buffer first
                memcpy(m_pBuf + m_nWritePos, buf, leftcount);

                // Move the write pointer. If the area on the right of the write
                // pointer can put down the remaining data, it will be offset to
                // the `cont-leftcount` position, Otherwise, it will be shifted
                // to the read pointer position, indicating that the buffer is
                // full and the redundant data will be discarded.
                m_nWritePos = (m_nReadPos > count - leftcount) ?
                                                count - leftcount : m_nWritePos;

                // Open up new memory along the end and write the remaining data
                memcpy(m_pBuf, buf + leftcount, m_nWritePos);
                m_bFull = false;

                return leftcount + m_nWritePos;
            }
        }
        // There is space left, and the write pointer is in front of the read pointer
        else if (m_nReadPos < m_nWritePos) {
            /* memory model
             (empty)                    (data)                  (empty)
             |-------------------|------------------|--------------------------|
                            m_nReadPos         m_nWritePos     (leftcount)
             */
            // Calculate the remaining buffer size (from the write position to
            // the end of the buffer)
            int leftcount = m_nBufSize - m_nWritePos;
            if (leftcount > count) {  // Space is enough
                // Write into buffer
                memcpy(m_pBuf + m_nWritePos, buf, count);

                m_nWritePos += count;
                m_bFull = false;
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);
                return count;
            }
            // There is not enough space left on the right side of the write
            // pointer to put down the data
            else {
                // First fill up the remaining space on the right side of the
                // write pointer, and then see if the remaining data can be put
                // down on the left side of the read pointer
                memcpy(m_pBuf + m_nWritePos, buf, leftcount);

                // Move the write pointer. If the area on the left of the read
                // pointer can put down the remaining data, it will be offset to
                // the `count - leftcount` position, Otherwise, it will be shifted
                // to the read pointer position, indicating that the cache is
                // full and the redundant data will NOT be discarded,
                // so DiscardedRead(), then recall function Write()
                m_nWritePos = (m_nReadPos >= count - leftcount) ?
                                                 count - leftcount : m_nReadPos;
                // Open up new memory along the end and write the remaining data
                memcpy(m_pBuf, buf + leftcount, m_nWritePos);
                m_bFull = (m_nReadPos == m_nWritePos);
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);

                if (m_bFull) {
                    DiscardedRead(count);
                    return Write(buf + (leftcount + m_nWritePos), \
                                             count - (leftcount + m_nWritePos));
                }
                else {
                    return leftcount + m_nWritePos;
                }
            }
        }
        // The read pointer precedes the write pointer
        else {
            /* memory model
             (unread)                 (read)                     (unread)
             |-------------------|----------------------------|----------------|
                            m_nWritePos    (leftcount)    m_nReadPos
             */
            int leftcount = m_nReadPos - m_nWritePos;
            if (leftcount > count) {
                // There is enough spare space for storage
                memcpy(m_pBuf + m_nWritePos, buf, count);
                m_nWritePos += count;
                m_bFull = false;
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);
                return count;
            }
            else {
                // When the remaining space is insufficient, the following data
                // shall NOT be discarded, so DiscardedRead(), then recall
                // function Write()
                memcpy(m_pBuf + m_nWritePos, buf, leftcount);
                m_nWritePos += leftcount;

                m_bFull = (m_nReadPos == m_nWritePos);
                if (m_bFull) {
                    DiscardedRead(count);
                    return Write(buf + leftcount, count - leftcount);
                }
                else {
                    m_bFull = (m_nReadPos == m_nWritePos);
                    assert(m_bFull);
                    assert(m_nReadPos <= m_nBufSize);
                    assert(m_nWritePos <= m_nBufSize);
                    return leftcount;
                }
            }
        }
    }

    int Read(T* buf, int count)
    {
        Mutex::AutoLock lock(m_Lock);

        if (count <= 0) {
            return 0;
        }

        m_bFull = false;

        if (m_bEmpty) {
            return 0;
        }

        // When buffer if full
        if (m_nReadPos == m_nWritePos) {
            /* memory model
                    (data)       m_nReadPos                (data)
             |------------------------|----------------------------------------|
                                 m_nWritePos         m_nBufSize
             */
            int leftcount = m_nBufSize - m_nReadPos;
            if (leftcount > count) {
                memcpy(buf, m_pBuf + m_nReadPos, count);
                m_nReadPos += count;
                m_bEmpty = (m_nReadPos == m_nWritePos);
                return count;
            }
            else {
                memcpy(buf, m_pBuf + m_nReadPos, leftcount);
                // If the area to the left of the write pointer can read out the
                // remaining data, it will be shifted to the `count - leftcount`
                // position. Otherwise, it will be offset to the write pointer
                // position, indicating that the cache is empty
                m_nReadPos = (m_nWritePos > count - leftcount) ?
                                                count - leftcount : m_nWritePos;
                memcpy(buf + leftcount, m_pBuf, m_nReadPos);
                m_bEmpty = (m_nReadPos == m_nWritePos);
                return leftcount + m_nReadPos;
            }
        }
        else if (m_nReadPos < m_nWritePos) {
        // Write pointer before (unread data is continuous)
            /* memory model
             (read)                 (unread)                      (read)
             |-------------------|------------------------|--------------------|
                            m_nReadPos                m_nWritePos         m_nBufSize
             */
            int leftcount = m_nWritePos - m_nReadPos;
            int icount = (leftcount > count) ? count : leftcount;
            memcpy(buf, m_pBuf + m_nReadPos, icount);
            m_nReadPos += icount;
            m_bEmpty = (m_nReadPos == m_nWritePos);
            assert(m_nReadPos <= m_nBufSize);
            assert(m_nWritePos <= m_nBufSize);
            return icount;
        }
        else {
        // Read pointer in front
            /* memory model
             (unread)                (read)                      (unread)
             |-------------------|--------------------|------------------------|
                            m_nWritePos           m_nReadPos              m_nBufSize

             */
            int leftcount = m_nBufSize - m_nReadPos;
            // The data to be read out is continuous and on the right of the
            // reading pointer m_nReadPos<=count<=m_nBufSize
            if (leftcount > count) {
                memcpy(buf, m_pBuf + m_nReadPos, count);
                m_nReadPos += count;
                m_bEmpty = (m_nReadPos == m_nWritePos);
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);
                return count;
            }
            // The data to be read out is discontinuous, which is on the right
            // of the read pointer and the left of the write pointer respectively
            else {
                // First read the data to the right of the reading pointer
                memcpy(buf, m_pBuf + m_nReadPos, leftcount);

                // Move the position of the read pointe. If the area to the left
                // of the write pointer can read out the remaining data, it will
                // be offset to the `cont-leftcount` position,
                // Otherwise, it will be offset to the write pointer position,
                // indicating that the cache is empty and the redundant data
                // will be discarded
                m_nReadPos = (m_nWritePos >= count - leftcount) ?
                                                count - leftcount : m_nWritePos;

                // Read the data to the left of the write pointer, after the
                // part that was read out above
                memcpy(buf + leftcount, m_pBuf, m_nReadPos);
                m_bEmpty = (m_nReadPos == m_nWritePos);
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);
                return leftcount + m_nReadPos;
            }
        }
    }

    int DiscardedRead(int count)
    {
        Mutex::AutoLock lock(m_Lock);

        if (count > m_nBufSize) {
            return -1;
        }

        /**
         * Nothing in it is nothing to give up. The read position standing where
         * the write position stands is how both "there is nothing in it" and
         * "there is no room left in it" look, and only m_bEmpty says which of
         * them it is; without asking it, giving up `count` of it moves the read
         * position past the write position, and from then on this answers that
         * it holds bytes - a length, and bytes that come out of it - that
         * nobody ever put in. What is in such a place is whatever the memory
         * was holding when it was asked for, and that is what is then read out
         * as though it had been written.
         */
        if (m_bEmpty) {
            return 0;
        }

        /**
         * Giving up what is in it is making room, so it is not full afterwards,
         * however full it was when it was asked. m_bFull is asked before the
         * two positions are (see GetLength()), and a buffer that says it is
         * full answers with the whole of it however little is in it.
         */
        m_bFull = false;

        // When buffer if full
        if (m_nReadPos == m_nWritePos) {
            /* memory model
                    (data)       m_nReadPos                (data)
             |------------------------|----------------------------------------|
                                 m_nWritePos         m_nBufSize
             */
            int leftcount = m_nBufSize - m_nReadPos;
            if (leftcount > count) {
                m_nReadPos += count;
                m_bEmpty = (m_nReadPos == m_nWritePos);
                return count;
            }
            else {
                // If the area to the left of the write pointer can read out the
                // remaining data, it will be shifted to the `count - leftcount`
                // position. Otherwise, it will be offset to the write pointer
                // position, indicating that the cache is empty
                m_nReadPos = (m_nWritePos > count - leftcount) ?
                                                count - leftcount : m_nWritePos;
                m_bEmpty = (m_nReadPos == m_nWritePos);
                return leftcount + m_nReadPos;
            }
        }
        else if (m_nReadPos < m_nWritePos) {
        // Write pointer before (unread data is continuous)
            /* memory model
             (read)                 (unread)                      (read)
             |-------------------|------------------------|--------------------|
                            m_nReadPos                m_nWritePos         m_nBufSize
             */
            int leftcount = m_nWritePos - m_nReadPos;
            int icount = (leftcount > count) ? count : leftcount;
            m_nReadPos += icount;
            m_bEmpty = (m_nReadPos == m_nWritePos);
            assert(m_nReadPos <= m_nBufSize);
            assert(m_nWritePos <= m_nBufSize);
            return icount;
        }
        else {
        // Read pointer in front
            /* memory model
             (unread)                (read)                      (unread)
             |-------------------|--------------------|----_-------------------|
                            m_nWritePos           m_nReadPos              m_nBufSize

             */
            int leftcount = m_nBufSize - m_nReadPos;
            // The data to be read out is continuous and on the right of the
            // reading pointer m_nReadPos<=count<=m_nBufSize
            if (leftcount > count) {
                m_nReadPos += count;
                m_bEmpty = (m_nReadPos == m_nWritePos);
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);
                return count;
            }
            // The data to be read out is discontinuous, which is on the right
            // of the read pointer and the left of the write pointer respectively
            else {
                // Move the position of the read pointe. If the area to the left
                // of the write pointer can read out the remaining data, it will
                // be offset to the `cont-leftcount` position,
                // Otherwise, it will be offset to the write pointer position,
                // indicating that the cache is empty and the redundant data
                // will be discarded
                m_nReadPos = (m_nWritePos >= count - leftcount) ?
                                                count - leftcount : m_nWritePos;

                m_bEmpty = (m_nReadPos == m_nWritePos);
                assert(m_nReadPos <= m_nBufSize);
                assert(m_nWritePos <= m_nBufSize);
                return leftcount + m_nReadPos;
            }
        }
    }

    int Write(const String &string)
    {
        return Write((const char*)string, string.GetByteLength()+1);
    }

    int ReadString(String &string) {
        int len = GetLength();
        if (len <= 0) {
            /**
             * There is nothing to read out, and the string keeps what it holds.
             * Reserving room for one byte and reading nothing into it would
             * hand the caller an empty string, in place of the one it had.
             */
            return 0;
        }

        ECode ec = string.Reserve(len + 1);
        if (FAILED(ec)) {
            return -1;
        }

        /**
         * Reserve() has nothing to reserve in a String that has never been
         * given any, and what is read out below would have nowhere to go. Give
         * it some first, then let Reserve() have the last word about the size.
         */
        if (nullptr == (const char*)string) {
            string = String("");
            ec = string.Reserve(len + 1);
            if (FAILED(ec)) {
                return -1;
            }
        }

        int count = Read((char*)(const char*)string, len);
        if (count < 0) {
            count = 0;
        }

        /**
         * What comes out is a run of bytes: the length is the length of the
         * data in the buffer, not of the String that was written into it, and
         * nothing puts a null at the end of them. Terminate, in the room that
         * Reserve(len + 1) made for exactly that.
         */
        ((char*)(const char*)string)[count] = '\0';
        return count;
    }

    /**
     * Where the reading and the writing stand, asked of one moment: what is
     * answered is a place, and a place that another thread is moving while it
     * is being asked for is not one that was ever stood in - the answer has to
     * be taken while nobody is moving it.
     *
     * What is answered is where they stood when it was asked, which is not
     * where they stand when it is looked at: a place is a place at the moment
     * it is taken, and the buffer goes on being written into and read out of
     * after that. Whoever asks for one of these to hold on to is asking for
     * something that is already behind.
     */
    int GetReadPos()
    {
        Mutex::AutoLock lock(m_Lock);

        return m_nReadPos;
    }

    int GetWritePos()
    {
        Mutex::AutoLock lock(m_Lock);

        return m_nWritePos;
    }

public:
    ECode ec;

private:
    /**
     * What is in it: where the reading and the writing stand, and the two
     * things that say which of "there is nothing in it" and "there is no room
     * left in it" the standing-together of those two means.
     *
     * Every one of these is read and written under m_Lock, and never
     * otherwise: Write(), Read(), DiscardedRead(), Clear(), GetLength(),
     * GetReadPos(), GetWritePos(), isFull() and isEmpty() all take it, so no
     * answer is ever taken while another is being moved. It is a recursive
     * lock, which is what lets Write() ask for it again when it calls
     * DiscardedRead() to make room, and again when it comes back for what did
     * not fit.
     */
    bool    m_bEmpty, m_bFull;
    T      *m_pBuf;
    size_t  m_nBufSize;
    int     m_nReadPos;
    int     m_nWritePos;

    Mutex  *m_Lock;
};

} // namespace como

#endif // __CIRCLE_BUFFER_H__

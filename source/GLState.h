#pragma once

#include <FFGLSDK.h>

namespace slowscan
{
/**
	The host's GL state, saved on the way into a GL entry point and put back
	on the way out, by whichever return.

	Resolume renders the rest of the composition with whatever context it gets
	back, and every `ffglex::Scoped*` binding resets to 0 on exit rather than
	to what the host had. Before this guard a draw left the host with no
	program, no vertex array, texture units 0 and 1 unbound, the active unit
	moved, its pixel-pack buffer unbound, pack and unpack alignment at 1, and
	-- on the frame the readback buffer was allocated -- a clear colour of
	transparent black. None of that shows in an offline harness, which sets
	its own state before every frame.

	The other way round as well: blending, depth, scissor and culling are off
	for this plugin's passes, and the pixel-store state its readback and
	upload assume (no pixel buffer bound, rows packed tight) is set, so a host
	that hands over anything else cannot reach the picture. A blend left on
	added the clip under the readback into last frame's and the picture under
	the output; a scissor clipped both passes.

	`sstest --glstate` dirties all of it, draws, and compares.
*/
class HostGLState
{
public:
	HostGLState()
	{
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer );
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		glGetBooleanv( GL_COLOR_WRITEMASK, colourMask );
		blend       = glIsEnabled( GL_BLEND );
		depthTest   = glIsEnabled( GL_DEPTH_TEST );
		scissorTest = glIsEnabled( GL_SCISSOR_TEST );
		cullFace    = glIsEnabled( GL_CULL_FACE );
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vertexArray );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		for( int unit = 0; unit < kUnits; ++unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glGetIntegerv( GL_TEXTURE_BINDING_2D, &texture2D[ unit ] );
		}
		glActiveTexture( GL_TEXTURE0 );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		for( int i = 0; i < kStores; ++i )
			glGetIntegerv( kStore[ i ], &store[ i ] );

		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_SCISSOR_TEST );
		glDisable( GL_CULL_FACE );
		glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, 0 );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, 0 );
		//Row length and skips to 0; the alignments are set where they are used.
		for( int i = 2; i < kStores; ++i )
			glPixelStorei( kStore[ i ], 0 );
	}

	~HostGLState()
	{
		if( !restoreOnExit )
			return;
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFramebuffer ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFramebuffer ) );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		glColorMask( colourMask[ 0 ], colourMask[ 1 ], colourMask[ 2 ], colourMask[ 3 ] );
		enable( GL_BLEND, blend );
		enable( GL_DEPTH_TEST, depthTest );
		enable( GL_SCISSOR_TEST, scissorTest );
		enable( GL_CULL_FACE, cullFace );
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vertexArray ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		for( int unit = kUnits - 1; unit >= 0; --unit )
		{
			glActiveTexture( static_cast< GLenum >( GL_TEXTURE0 + unit ) );
			glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( texture2D[ unit ] ) );
		}
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, static_cast< GLuint >( packBuffer ) );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		for( int i = 0; i < kStores; ++i )
			glPixelStorei( kStore[ i ], store[ i ] );
	}

	/// The viewport the host handed over: the output's size, which Resolume
	/// changes without reinitialising the plugin.
	const GLint* Viewport() const { return viewport; }

	/// False leaves the state as the passes left it: the negative control
	/// for `sstest --glstate`. The plugin never clears it.
	bool restoreOnExit = true;

	HostGLState( const HostGLState& ) = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void enable( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}

	/// The units the passes bind: the clip on 0, the received picture on 1.
	static constexpr int kUnits = 2;
	/// The pixel-store state the readback and the upload depend on. The two
	/// alignments first: they are not zeroed on the way in.
	static constexpr int kStores = 8;
	static constexpr GLenum kStore[ kStores ] = {
		GL_PACK_ALIGNMENT, GL_UNPACK_ALIGNMENT,
		GL_PACK_ROW_LENGTH, GL_PACK_SKIP_ROWS, GL_PACK_SKIP_PIXELS,
		GL_UNPACK_ROW_LENGTH, GL_UNPACK_SKIP_ROWS, GL_UNPACK_SKIP_PIXELS,
	};

	GLint drawFramebuffer    = 0;
	GLint readFramebuffer    = 0;
	GLint viewport[ 4 ]      = {};
	GLfloat clearColour[ 4 ] = {};
	GLboolean colourMask[ 4 ] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
	GLboolean blend          = GL_FALSE;
	GLboolean depthTest      = GL_FALSE;
	GLboolean scissorTest    = GL_FALSE;
	GLboolean cullFace       = GL_FALSE;
	GLint program            = 0;
	GLint vertexArray        = 0;
	GLint arrayBuffer        = 0;
	GLint activeTexture      = GL_TEXTURE0;
	GLint texture2D[ kUnits ] = {};
	GLint packBuffer         = 0;
	GLint unpackBuffer       = 0;
	GLint store[ kStores ]   = {};
};

} // namespace slowscan

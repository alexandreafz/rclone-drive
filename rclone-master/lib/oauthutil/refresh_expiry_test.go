package oauthutil

import (
	"testing"
	"time"

	"github.com/rclone/rclone/fs/config/configmap"
	"github.com/stretchr/testify/assert"
	"github.com/stretchr/testify/require"
	"golang.org/x/oauth2"
)

func TestPutTokenRefreshExpiry(t *testing.T) {
	fresh := func(extra map[string]any) *oauth2.Token {
		extra["access_token"] = "x"
		return (&oauth2.Token{AccessToken: "x"}).WithExtra(extra)
	}

	// Google app in "Testing": the refresh token has a fixed lifetime
	m := configmap.Simple{}
	require.NoError(t, PutToken("test", m, fresh(map[string]any{"refresh_token_expires_in": float64(7 * 24 * 3600)}), false))
	expiry, err := time.Parse(time.RFC3339, m[ConfigRefreshExpiry])
	require.NoError(t, err)
	assert.WithinDuration(t, time.Now().Add(7*24*time.Hour), expiry, 2*time.Minute)

	// published app: no lifetime sent
	require.NoError(t, PutToken("test", m, fresh(map[string]any{}), false))
	assert.Equal(t, "never", m[ConfigRefreshExpiry])

	// a token read back from the config says nothing about the lifetime
	m = configmap.Simple{}
	require.NoError(t, PutToken("test", m, &oauth2.Token{AccessToken: "x"}, false))
	_, found := m[ConfigRefreshExpiry]
	assert.False(t, found)
}

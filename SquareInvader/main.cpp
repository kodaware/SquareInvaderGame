#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

const int WINDOW_WIDTH = 800;	 // window width in pixels
const int WINDOW_HEIGHT = 600;	 // window height in pixels
const int PLAYER_SIZE = 40;
const int BULLET_SIZE = 10;
const int INVADER_SIZE = 40;
const float PLAYER_SPEED = 5.0f; // pixels per frame
const float BULLET_SPEED = 8.0f; // pixels per frame
const float INVADER_SPEED = 2.0f; // pixels per frame
const int STARTING_LIVES = 3;

int main(int argc, char* argv[])
{
	// Initialize SDL
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
		return 1;
	}
	SDL_Window* window = SDL_CreateWindow(
		"SDL3 Game", 
		WINDOW_WIDTH, WINDOW_HEIGHT, 
		0 // flags: 0 means a plain default window
	);
	if (!window)
	{
		SDL_Log("Failed to create window: %s", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
	if (!renderer)
	{
		SDL_Log("Failed to create renderer: %s", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	// Player (green, near the bottom)
	float playerX = (WINDOW_WIDTH - PLAYER_SIZE) / 2.0f; // center horizontally
	float playerY = WINDOW_HEIGHT - PLAYER_SIZE - 10.0f; // 10 pixels from the bottom

	// Bullet (yellow, fired upward; only one allowed at a time)
	float bulletX = 0.0f;
	float bulletY = 0.0f;
	bool bulletActive = false;

	// Invader (red, starts top-left and marches sideways)
	float invaderX = 0.0f;
	float invaderY = 10.0f;
	float invaderSpeedX = INVADER_SPEED; // positive means moving right, negative means moving left

	// Game state
	int score = 0;
	int lives = STARTING_LIVES;
	bool gameOver = false;

	Uint64 lastTime = SDL_GetTicks(); // get the current time in milliseconds

	bool running = true;
	SDL_Event event;

	while (running)
	{
		// -- Events --
		while (SDL_PollEvent(&event))
		{
			switch (event.type)
			{
			case SDL_EVENT_QUIT:
				running = false;
				break;
			case SDL_EVENT_KEY_DOWN:
				if (event.key.scancode == SDL_SCANCODE_ESCAPE)
				{
					running = false;
				}
				else if (event.key.scancode == SDL_SCANCODE_SPACE && !bulletActive && !gameOver) 
				{
					// Spawn a bullet centered on top of the player
					bulletX = playerX + (PLAYER_SIZE - BULLET_SIZE) / 2.0f;
					bulletY = playerY - BULLET_SIZE;
					bulletActive = true;
				}
				break;	
			default:
				break;
			}
		}

		// -- Delta time --
		Uint64 now = SDL_GetTicks();
		float deltaTime = (now - lastTime) / 1000.0f; // seconds
		lastTime = now;

		// Handle keyboard input for movement
		if (!gameOver)
		{
			const bool* keys = SDL_GetKeyboardState(nullptr);

			if (keys[SDL_SCANCODE_A]) playerX -= PLAYER_SPEED ; // move left
			if (keys[SDL_SCANCODE_D]) playerX += PLAYER_SPEED ; // move right

			// Keep the player on the screen
			if(playerX < 0.0f) playerX = 0.0f;
			if(playerX > WINDOW_WIDTH - PLAYER_SIZE) playerX = WINDOW_WIDTH - PLAYER_SIZE;	
		}		

		// Moving the bullet upward if it's active and hit detection with the invader
		if (bulletActive && !gameOver)
		{
			bulletY -= BULLET_SPEED; // negative Y = moving up
			
			// Did it fly off the top of the screen?
			if (bulletY + BULLET_SIZE < 0.0f)
			{
				bulletActive = false;
			}

			// Collision check - axis -aligned bounding box (AABB) collision detection
			bool overlapX = bulletX < invaderX + INVADER_SIZE && bulletX + BULLET_SIZE > invaderX;
			bool overlapY = bulletY < invaderY + INVADER_SIZE && bulletY + BULLET_SIZE > invaderY;
			if (overlapX && overlapY)
			{
				// Hit! Score a point, reset bullet and invader
				score++;
				bulletActive = false;

				invaderX = 0.0f;
				invaderY = 10.0f;
				invaderSpeedX = INVADER_SPEED; // reset to moving right
			}
		}

		// Move the invader sideways and player's lives if it reaches the bottom
		if (!gameOver)
		{
			invaderX += invaderSpeedX;

			// Reached the right edge - drop down and head left
			if (invaderX + INVADER_SIZE >= WINDOW_WIDTH)
			{
				invaderX = WINDOW_WIDTH - INVADER_SIZE;
				invaderY += INVADER_SIZE; // drop down
				invaderSpeedX = -INVADER_SPEED; // head left
			}
			else if (invaderX <= 0.0f) // Reached the left edge - drop down and head right
			{
				invaderX = 0.0f;
				invaderY += INVADER_SIZE; // drop down
				invaderSpeedX = INVADER_SPEED; // head right
			}

			// Did the invader reach the player's row? If so, lose a life and reset the invader
			if (invaderY + INVADER_SIZE >= playerY)
			{
				lives--;
				invaderX = 0.0f;
				invaderY = 10.0f;
				invaderSpeedX = INVADER_SPEED; // reset to moving right
				
				// No lives left? End the game
				gameOver = (lives <= 0);
			}
		}

		// Clear the screen
		if (gameOver)
		{
			SDL_SetRenderDrawColor(renderer, 60, 0, 0, 255); // dark red
		}
		else 
		{
			SDL_SetRenderDrawColor(renderer, 30, 30, 30, 255); // dark grey
		}
		SDL_RenderClear(renderer);

		// Player - green when alive, dimmer green when game over
		int playerGreen = gameOver ? 80 : 200;
		SDL_SetRenderDrawColor(renderer, 0, playerGreen, 0, 255); // green
		SDL_FRect playerRect = { playerX, playerY, (float)PLAYER_SIZE, (float)PLAYER_SIZE };
		SDL_RenderFillRect(renderer, &playerRect);

		// Bullet (only when active)
		if (bulletActive)
		{
			SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255); // yellow
			SDL_FRect bulletRect = { bulletX, bulletY, (float)BULLET_SIZE, (float)BULLET_SIZE };
			SDL_RenderFillRect(renderer, &bulletRect);
		}

		// Invader
		SDL_SetRenderDrawColor(renderer, 200, 0, 0, 255); // red
		SDL_FRect invaderRect = { invaderX, invaderY, (float)INVADER_SIZE, (float)INVADER_SIZE };
		SDL_RenderFillRect(renderer, &invaderRect);

		// Present the rendered frame
		SDL_RenderPresent(renderer);

		// Delay to cap the frame rate (optional)
		SDL_Delay(16); // ~60 FPS
	}

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return 0;
}
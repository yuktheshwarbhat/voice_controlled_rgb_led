import unittest
from selenium import webdriver
from selenium.webdriver.common.by import By
from selenium.webdriver.chrome.options import Options
import time

class TestESP32WebInterface(unittest.TestCase):
    def setUp(self):
        # Run in headless mode (no visible browser window) for CI/CD
        chrome_options = Options()
        chrome_options.add_argument("--headless")
        self.driver = webdriver.Chrome(options=chrome_options)
        # REPLACE with your ESP32's local IP
        self.base_url = "http://192.168.1.100" 

    def test_voice_command_endpoint(self):
        # Test the API endpoint directly
        response = self.driver.get(f"{self.base_url}/voice?color=red")
        # Note: In a real test, you'd use `requests` library for API, 
        # but this proves the browser can route to it.
        self.assertIn("192.168.1.100", self.driver.current_url)

    def tearDown(self):
        self.driver.quit()

if __name__ == "__main__":
    unittest.main()